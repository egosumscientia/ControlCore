#!/usr/bin/env python3
"""Static, offline structural checks for the Ansible deployment tree."""

from __future__ import annotations

import re
import sys
from pathlib import Path
from typing import Any

import yaml

ROOT = Path(__file__).resolve().parents[1]
DEPLOY = ROOT.parent

TASK_DIRECTIVE_KEYS = {
    "name",
    "when",
    "tags",
    "become",
    "become_user",
    "become_method",
    "register",
    "notify",
    "loop",
    "loop_control",
    "with_items",
    "with_dict",
    "with_fileglob",
    "vars",
    "no_log",
    "changed_when",
    "failed_when",
    "until",
    "retries",
    "delay",
    "delegate_to",
    "run_once",
    "ignore_errors",
    "check_mode",
    "environment",
    "args",
    "block",
    "rescue",
    "always",
    "listen",
    "connection",
    "collections",
    "any_errors_fatal",
    "gather_facts",
    "hosts",
    "roles",
    "pre_tasks",
    "post_tasks",
}

SECRET_WORDS = re.compile(r"secret|password|token|credential|ecr login", re.IGNORECASE)
SECRET_FILES = re.compile(r"(production\.env|backup\.env|metrics-token)$")
ALLOWED_AWS_SERVICES = {"ecr", "secretsmanager", "s3", "ssm"}
ALLOWED_AWS_HELP = {"--version"}

errors: list[str] = []


def task_files() -> list[Path]:
    files = [ROOT / "site.yml", ROOT / "verify.yml", ROOT / "tests" / "contracts.yml"]
    files += sorted((ROOT / "roles").glob("*/tasks/*.yml"))
    files += sorted((ROOT / "roles").glob("*/handlers/*.yml"))
    return [path for path in files if path.exists()]


def walk_tasks(items: list[Any], source: Path) -> None:
    for task in items:
        if not isinstance(task, dict):
            errors.append(f"{source}: non-mapping task entry {task!r}")
            continue
        if "name" not in task:
            errors.append(f"{source}: task without name: {task!r}")
        modules = [key for key in task if key not in TASK_DIRECTIVE_KEYS]
        if not modules:
            # A block with sub-tasks still has block/rescue/always.
            for section in ("block", "rescue", "always"):
                if section in task and isinstance(task[section], list):
                    walk_tasks(task[section], source)
            continue

        for key in modules:
            if key in {"ansible.builtin.command", "ansible.builtin.shell"}:
                if not any(option in task for option in ("changed_when", "creates", "removes")):
                    errors.append(f"{source}: {task.get('name')} runs {key} without changed_when/creates")
                if key == "ansible.builtin.shell" and "no_log" not in task:
                    if "ecr" in str(task.get("name", "")).lower():
                        errors.append(f"{source}: {task.get('name')} shell task may expose secrets without no_log")

            if key in {"ansible.builtin.copy", "ansible.builtin.template"}:
                dest = str(task.get(key, {}).get("dest", ""))
                if SECRET_FILES.search(dest):
                    mode = str(task.get(key, {}).get("mode", "0"))
                    if mode.lstrip("0") not in {"600", "640"}:
                        errors.append(f"{source}: {task.get('name')} writes {dest} with mode {mode}")

            if key in {"ansible.builtin.apt", "ansible.builtin.package"}:
                if task.get(key, {}).get("state") == "latest":
                    errors.append(f"{source}: {task.get('name')} uses state=latest")

            if SECRET_WORDS.search(str(task.get("name", ""))):
                if task.get("no_log") is not True:
                    errors.append(f"{source}: secret-related task lacks no_log: {task.get('name')}")

            if task.get("ignore_errors") is True:
                errors.append(f"{source}: {task.get('name')} ignores errors")

        for section in ("block", "rescue", "always"):
            if section in task and isinstance(task[section], list):
                walk_tasks(task[section], source)


def check_yaml_and_tasks() -> None:
    playbooks = {ROOT / "site.yml", ROOT / "verify.yml", ROOT / "tests" / "contracts.yml"}
    for path in task_files():
        try:
            document = yaml.safe_load(path.read_text(encoding="utf-8"))
        except yaml.YAMLError as exc:
            errors.append(f"{path}: invalid YAML: {exc}")
            continue
        if not isinstance(document, list):
            errors.append(f"{path}: expected a YAML list")
            continue
        if path in playbooks:
            for play in document:
                if not isinstance(play, dict):
                    errors.append(f"{path}: play is not a mapping")
                    continue
                for section in ("pre_tasks", "tasks", "post_tasks"):
                    if isinstance(play.get(section), list):
                        walk_tasks(play[section], path)
        else:
            walk_tasks(document, path)


def check_artifacts() -> None:
    compose = yaml.safe_load((DEPLOY / "docker" / "compose.aws.yaml").read_text(encoding="utf-8"))
    services = compose.get("services", {})
    for name in ("db", "prometheus", "proxy"):
        image = str(services.get(name, {}).get("image", ""))
        if not image or image.endswith(":latest") or ":" not in image:
            errors.append(f"compose.aws.yaml: {name} image is not pinned ({image!r})")
    if not services.get("api", {}).get("read_only"):
        errors.append("compose.aws.yaml: api is not read-only")
    if services.get("api", {}).get("privileged"):
        errors.append("compose.aws.yaml: api must not be privileged")
    if "build" in services.get("api", {}):
        errors.append("compose.aws.yaml: the production stack must not build images on the host")
    for name in ("db", "api", "prometheus", "proxy"):
        if services.get(name, {}).get("restart") != "unless-stopped":
            errors.append(f"compose.aws.yaml: {name} must restart unless-stopped")

    compose_text = (DEPLOY / "docker" / "compose.aws.yaml").read_text(encoding="utf-8")
    env_template = (
        ROOT / "roles" / "app" / "templates" / "production.env.j2"
    ).read_text(encoding="utf-8")
    compose_vars = set(re.findall(r"\$\{(CONTROLCORE_[A-Z0-9_]+)", compose_text))
    template_vars = set(re.findall(r"^(CONTROLCORE_[A-Z0-9_]+)=", env_template, re.MULTILINE))
    missing = compose_vars - template_vars
    if missing:
        errors.append(f"compose.aws.yaml: variables absent from production.env template: {sorted(missing)}")

    data_tasks = (ROOT / "roles" / "data_volume" / "tasks" / "main.yml").read_text(encoding="utf-8")
    if "force: false" not in data_tasks:
        errors.append("data_volume: filesystem module must set force: false (never reformat)")
    if "state: mounted" not in data_tasks:
        errors.append("data_volume: mount must use state: mounted")
    if re.search(r"\bmkfs(\.|\s|$)", data_tasks):
        errors.append("data_volume: raw mkfs command is forbidden; use the filesystem module")

    terraform = (DEPLOY / "aws" / "main.tf").read_text(encoding="utf-8")
    for forbidden in (
        'resource "aws_db_instance"',
        'resource "aws_nat_gateway"',
        'resource "aws_lb"',
        'resource "aws_alb"',
        'resource "aws_cloudfront_distribution"',
    ):
        if forbidden in terraform:
            errors.append(f"main.tf: forbidden resource {forbidden}")
    if "prevent_destroy = true" not in terraform:
        errors.append("main.tf: data volume prevent_destroy is missing")
    if re.search(r'from_port\s*=\s*22\b', terraform):
        errors.append("main.tf: SSH ingress is present")

    for path in sorted(ROOT.rglob("*")):
        if path.suffix not in {".yml", ".yaml", ".sh", ".py"} or "tests/fixtures" in str(path):
            continue
        if path.name == "check_structure.py":
            continue
        text = path.read_text(encoding="utf-8", errors="ignore")
        if "terraform apply" in text or "terraform plan" in text:
            errors.append(f"{path}: offline tree mentions terraform apply/plan")
        for match in re.finditer(r"(?<![\w.-])aws\s+([a-z0-9-]+)", text):
            service = match.group(1)
            if service in ALLOWED_AWS_HELP:
                continue
            if service not in ALLOWED_AWS_SERVICES:
                errors.append(f"{path}: unexpected AWS CLI service {service}")


def main() -> int:
    check_yaml_and_tasks()
    check_artifacts()
    if errors:
        for error in errors:
            print(f"ERROR: {error}", file=sys.stderr)
        return 1
    print("static Ansible/Terraform structure checks passed")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
