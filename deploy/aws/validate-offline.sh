#!/usr/bin/env bash
# Offline Terraform validation for ControlCore.
#
# This script intentionally exposes no plan/apply path. It removes AWS
# credential sources from the environment, disables IMDS, runs only fmt,
# init -backend=false, validate and mock-provider tests, and then checks the
# architectural prohibitions statically.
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
export TF_IN_AUTOMATION=1
export TF_INPUT=0

echo "== terraform fmt -check"
terraform fmt -check -recursive

echo "== terraform init -backend=false (providers only, no backend, no AWS)"
terraform init -backend=false -input=false -no-color

echo "== terraform validate"
terraform validate -no-color

echo "== terraform test (mock providers only)"
terraform test -no-color -test-directory=tests

echo "== static prohibitions"
if grep -RInE '^\s*resource\s+"aws_(db_instance|rds_|nat_gateway|lb|alb|cloudfront)' --include='*.tf' .; then
  echo "ERROR: managed database, NAT or load balancer resource found." >&2
  exit 1
fi

if grep -RInE '^\s*data\s+"aws_(ami|availability_zones|caller_identity|region|partition)' --include='*.tf' .; then
  echo "ERROR: plan-time AWS discovery data source found." >&2
  exit 1
fi

if grep -RIn 'prevent_destroy' main.tf | grep -q 'true'; then
  echo "data volume prevent_destroy: present"
else
  echo "ERROR: data volume prevent_destroy is missing." >&2
  exit 1
fi

echo "== offline Terraform validation passed; no AWS API call was made"
