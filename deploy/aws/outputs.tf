output "api_public_ip" {
  description = "Elastic IP of the API instance."
  value       = aws_eip.api.public_ip
}

output "api_url" {
  description = "Public URL. TLS requires domain_name and a DNS A record."
  value       = var.domain_name == "" ? "http://${aws_eip.api.public_ip}" : "https://${var.domain_name}"
}

output "ecr_repository_url" {
  description = "Push the image built with deploy/docker/Dockerfile here."
  value       = aws_ecr_repository.api.repository_url
}

output "rds_endpoint" {
  description = "Private PostgreSQL endpoint (not reachable from the internet)."
  value       = aws_db_instance.main.address
}

output "backup_bucket" {
  description = "S3 bucket for nightly logical backups."
  value       = aws_s3_bucket.backups.bucket
}

output "admin_secret_arn" {
  description = "Secret with the initial administrator password."
  value       = aws_secretsmanager_secret.admin.arn
}

output "metrics_secret_arn" {
  description = "Bearer token accepted by /api/v1/metrics."
  value       = aws_secretsmanager_secret.metrics.arn
}

output "log_group" {
  description = "CloudWatch log group for API and proxy containers."
  value       = aws_cloudwatch_log_group.api.name
}

output "ssm_session" {
  description = "Start an administrative session without opening SSH."
  value       = "aws ssm start-session --target ${aws_instance.api.id}"
}

output "deploy_note" {
  description = "Reminder: terraform apply provisions billable resources."
  value       = "Review plan and costs before apply; no resource was provisioned by validation."
}
