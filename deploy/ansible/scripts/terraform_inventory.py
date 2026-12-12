#!/usr/bin/env python3
"""Generate a static Ansible inventory from local Terraform outputs.

This is an Ansible dynamic-inventory script (``--list`` / ``--host``). It reads
Terraform *state* only; it never calls AWS. The SSM connection plugin is used so
no SSH port, key pair or public administrative endpoint is required.

For offline contract tests, pass ``--outputs-file`` with a captured
``terraform output -json`` document.
"""

from __future__ import annotations

import argparse
import json
import os
import subprocess
import sys
from pathlib import Path
from typing import Any, NoReturn

DEFAULT_TERRAFORM_DIR = Path(__file__).resolve().parents[2] / "aws"

REQUIRED_OUTPUTS = (
    "instance_id",
    "instance_public_ip",
    "aws_region",
    "domain_name",
    "data_volume_id",
    "data_volume_size_gb",
    "image_uri",
    "backup_bucket",
    "ansible_transfer_bucket",
    "database_secret_arn",
    "admin_secret_arn",
    "metrics_secret_arn",
)


def fail(message: str) -> NoReturn:
    print(f"terraform_inventory: {message}", file=sys.stderr)
    raise SystemExit(1)


def load_outputs(path: Path | None, terraform_dir: Path) -> dict[str, Any]:
    if path is not None:
        try:
            raw = json.loads(path.read_text(encoding="utf-8"))
        except OSError as exc:
            fail(f"cannot read {path}: {exc}")
        except json.JSONDecodeError as exc:
            fail(f"invalid JSON in {path}: {exc}")
    else:
        env = {
            key: value
            for key, value in os.environ.items()
            if not key.startswith(("AWS_", "TF_"))
        }
        env["AWS_EC2_METADATA_DISABLED"] = "true"
        env["TF_INPUT"] = "0"
        env["TF_IN_AUTOMATION"] = "1"
        try:
            completed = subprocess.run(
                ["terraform", f"-chdir={terraform_dir}", "output", "-json"],
                check=True,
                capture_output=True,
                text=True,
                env=env,
            )
        except FileNotFoundError:
            fail("terraform is not installed")
        except subprocess.CalledProcessError as exc:
            fail(
                "terraform output failed; run authorized provisioning first "
                f"({exc.stderr.strip()})"
            )
        try:
            raw = json.loads(completed.stdout)
        except json.JSONDecodeError as exc:
            fail(f"terraform emitted invalid JSON: {exc}")

    if not isinstance(raw, dict):
        fail("terraform outputs must be a JSON object")

    values: dict[str, Any] = {}
    for name, entry in raw.items():
        if isinstance(entry, dict) and "value" in entry:
            values[name] = entry["value"]
        else:
            values[name] = entry

    missing = [name for name in REQUIRED_OUTPUTS if name not in values]
    if missing:
        fail(f"missing Terraform outputs: {', '.join(missing)}")
    return values


def host_vars(outputs: dict[str, Any]) -> dict[str, Any]:
    instance_id = outputs["instance_id"]
    if not str(instance_id).startswith("i-"):
        fail("instance_id is not an EC2 instance identifier")

    return {
        "ansible_connection": "amazon.aws.aws_ssm",
        "ansible_host": instance_id,
        "ansible_python_interpreter": "/usr/bin/python3",
        "ansible_aws_ssm_instance_id": instance_id,
        "ansible_aws_ssm_region": outputs["aws_region"],
        "ansible_aws_ssm_bucket_name": outputs["ansible_transfer_bucket"],
        "controlcore_instance_id": instance_id,
        "controlcore_public_ip": outputs["instance_public_ip"],
        "controlcore_aws_region": outputs["aws_region"],
        "controlcore_domain": outputs["domain_name"],
        "controlcore_image": outputs["image_uri"],
        "controlcore_data_volume_id": outputs["data_volume_id"],
        "controlcore_data_volume_size_gb": outputs["data_volume_size_gb"],
        "controlcore_backup_bucket": outputs["backup_bucket"],
        "controlcore_ansible_transfer_bucket": outputs["ansible_transfer_bucket"],
        "controlcore_database_secret_arn": outputs["database_secret_arn"],
        "controlcore_admin_secret_arn": outputs["admin_secret_arn"],
        "controlcore_metrics_secret_arn": outputs["metrics_secret_arn"],
    }


def build_inventory(outputs: dict[str, Any]) -> dict[str, Any]:
    vars_for_host = host_vars(outputs)
    return {
        "controlcore": {"hosts": ["controlcore-01"]},
        "_meta": {"hostvars": {"controlcore-01": vars_for_host}},
    }


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--list", action="store_true", help="emit the full inventory")
    parser.add_argument("--host", metavar="NAME", help="emit one host's variables")
    parser.add_argument(
        "--outputs-file",
        type=Path,
        default=(
            Path(os.environ["CONTROLCORE_TERRAFORM_OUTPUTS"])
            if os.environ.get("CONTROLCORE_TERRAFORM_OUTPUTS")
            else None
        ),
        help="captured terraform output JSON",
    )
    parser.add_argument("--terraform-dir", type=Path, default=DEFAULT_TERRAFORM_DIR)
    parser.add_argument("--pretty", action="store_true", help="indent the JSON output")
    args = parser.parse_args()

    outputs = load_outputs(args.outputs_file, args.terraform_dir)
    inventory = build_inventory(outputs)

    if args.host:
        payload: Any = inventory["_meta"]["hostvars"].get(args.host)
        if payload is None:
            fail(f"unknown host {args.host}")
    else:
        payload = inventory

    json.dump(payload, sys.stdout, indent=2 if args.pretty else None, sort_keys=True)
    sys.stdout.write("\n")


if __name__ == "__main__":
    main()
