#!/usr/bin/env bash
# Offline Ansible validation for ControlCore.
#
# No play is executed against a host. The contract play runs on localhost and
# only renders templates, parses artifacts and checks the Terraform output
# contract. AWS credentials and IMDS are removed from the environment.
set -euo pipefail

cd "$(dirname "$0")"

if [ "$#" -ne 0 ]; then
  echo "usage: ./validate-offline.sh   (this validator takes no arguments)" >&2
  exit 2
fi

# --- AWS access guard ------------------------------------------------------
unset AWS_ACCESS_KEY_ID AWS_SECRET_ACCESS_KEY AWS_SESSION_TOKEN \
      AWS_PROFILE AWS_DEFAULT_PROFILE AWS_ROLE_ARN \
      AWS_WEB_IDENTITY_TOKEN_FILE AWS_CONTAINER_CREDENTIALS_RELATIVE_URI \
      AWS_CONTAINER_CREDENTIALS_FULL_URI 2>/dev/null || true
export AWS_EC2_METADATA_DISABLED=true
export AWS_SHARED_CREDENTIALS_FILE=/dev/null
export AWS_CONFIG_FILE=/dev/null
export ANSIBLE_NOCOLOR=1
export ANSIBLE_HOST_KEY_CHECKING=False
export CONTROLCORE_TERRAFORM_OUTPUTS="${PWD}/tests/fixtures/terraform-outputs.json"
export PYTHONPYCACHEPREFIX="${TMPDIR:-/tmp}/controlcore-ansible-pycache"

ANSIBLE_PY="$(head -1 "$(command -v ansible)" | sed 's/^#!//')"

echo "== shell and Python syntax"
bash -n roles/backup/files/controlcore-backup
bash -n roles/backup/files/controlcore-restore
"${ANSIBLE_PY}" -m py_compile scripts/terraform_inventory.py tests/check_structure.py

echo "== static structure and idempotency guards"
"${ANSIBLE_PY}" tests/check_structure.py

echo "== required collection plugins"
ansible-doc -t connection amazon.aws.aws_ssm >/dev/null
ansible-doc -t module community.docker.docker_compose_v2 >/dev/null
ansible-doc -t module community.general.filesystem >/dev/null
ansible-doc -t module ansible.posix.mount >/dev/null

echo "== playbook syntax"
ansible-playbook -i tests/inventory-local.yml --syntax-check site.yml
ansible-playbook -i tests/inventory-local.yml --syntax-check verify.yml
ansible-playbook -i tests/inventory-local.yml --syntax-check tests/contracts.yml

echo "== offline contract play (localhost, no AWS)"
ansible-playbook -i tests/inventory-local.yml tests/contracts.yml

echo "== dynamic inventory from a captured Terraform output"
"${ANSIBLE_PY}" -c '
import sys
sys.path.insert(0, "scripts")
import terraform_inventory as inventory
assert (inventory.DEFAULT_TERRAFORM_DIR / "main.tf").is_file(), inventory.DEFAULT_TERRAFORM_DIR
print("default Terraform directory resolved")
'
ansible-inventory -i scripts/terraform_inventory.py --list \
  | "${ANSIBLE_PY}" -c '
import json, sys
data = json.load(sys.stdin)
hostvars = data["_meta"]["hostvars"]["controlcore-01"]
assert data["controlcore"]["hosts"] == ["controlcore-01"]
assert hostvars["ansible_connection"] == "amazon.aws.aws_ssm"
assert hostvars["ansible_aws_ssm_instance_id"].startswith("i-")
assert hostvars["controlcore_data_volume_id"].startswith("vol-")
print("inventory contract passed")
'

echo "== Prometheus configuration and rules"
promtool check rules ../observability/alerts.yml
tmpdir="$(mktemp -d)"
trap 'rm -rf "${tmpdir}"' EXIT
cp ../observability/alerts.yml "${tmpdir}/alerts.yml"
printf 'offline-validation-token\n' > "${tmpdir}/metrics-token"
sed -e "s#/etc/prometheus/alerts.yml#${tmpdir}/alerts.yml#" \
    -e "s#/etc/prometheus/metrics-token#${tmpdir}/metrics-token#" \
  ../observability/prometheus.yml > "${tmpdir}/prometheus.yml"
promtool check config "${tmpdir}/prometheus.yml"

echo "== offline Ansible validation passed; no host contacted, no AWS API call made"
