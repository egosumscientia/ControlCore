output "instance_id" {
  description = "EC2 instance used by Ansible over SSM."
  value       = aws_instance.api.id
}

output "instance_public_ip" {
  description = "Elastic IP. Point the domain A record here."
  value       = aws_eip.api.public_ip
}

output "instance_private_ip" {
  description = "Private IP of the ControlCore host."
  value       = aws_instance.api.private_ip
}

output "aws_region" {
  description = "Region expected by Ansible."
  value       = var.aws_region
}

output "domain_name" {
  description = "Domain configured for Caddy TLS."
  value       = var.domain_name
}

output "system_volume_id" {
  description = "Encrypted gp3 root volume (replaced with the instance)."
  value       = aws_instance.api.root_block_device[0].volume_id
}

output "data_volume_id" {
  description = "Encrypted gp3 data volume preserved independently of the instance."
  value       = aws_ebs_volume.data.id
}

output "data_volume_size_gb" {
  description = "Initial data volume size in GiB."
  value       = aws_ebs_volume.data.size
}

output "ecr_repository_url" {
  description = "Registry URL for the ControlCore image."
  value       = aws_ecr_repository.api.repository_url
}

output "image_uri" {
  description = "Fully qualified image URI Ansible deploys."
  value       = "${aws_ecr_repository.api.repository_url}:${var.image_tag}"
}

output "backup_bucket" {
  description = "S3 bucket for logical PostgreSQL backups and history archives."
  value       = aws_s3_bucket.backups.bucket
}

output "ansible_transfer_bucket" {
  description = "Temporary S3 bucket used by the Ansible SSM connection plugin."
  value       = aws_s3_bucket.ansible_transfer.bucket
}

output "database_secret_arn" {
  description = "Secret containing PostgreSQL username, password and database."
  value       = aws_secretsmanager_secret.database.arn
}

output "admin_secret_arn" {
  description = "Secret containing the initial administrator password."
  value       = aws_secretsmanager_secret.admin.arn
}

output "metrics_secret_arn" {
  description = "Secret containing the /api/v1/metrics bearer token."
  value       = aws_secretsmanager_secret.metrics.arn
}

output "ssm_session_command" {
  description = "Administrative shell without SSH."
  value       = "aws ssm start-session --target ${aws_instance.api.id} --region ${var.aws_region}"
}

output "ansible_inventory_command" {
  description = "Generate the Ansible inventory from local Terraform state."
  value       = "deploy/ansible/scripts/terraform_inventory.py --list"
}

output "deployment_note" {
  description = "This output is preparation only; no resource was provisioned by local validation."
  value       = "Review the plan and costs before any authorized apply. Local validation never calls AWS."
}
