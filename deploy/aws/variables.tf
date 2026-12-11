variable "aws_region" {
  description = "AWS region. Keep close to operators to reduce latency."
  type        = string
  default     = "us-east-1"
}

variable "project" {
  description = "Prefix for resource names."
  type        = string
  default     = "controlcore"
}

variable "domain_name" {
  description = "Public DNS name for Caddy automatic HTTPS. Empty serves HTTP on port 80 only."
  type        = string
  default     = ""
}

variable "instance_type" {
  description = "Graviton instance for the API and Caddy."
  type        = string
  default     = "t4g.small"
}

variable "db_instance_class" {
  description = "RDS PostgreSQL instance class."
  type        = string
  default     = "db.t4g.micro"
}

variable "db_allocated_storage_gb" {
  description = "Initial RDS gp3 storage in GiB."
  type        = number
  default     = 20
}

variable "vpc_cidr" {
  description = "VPC CIDR."
  type        = string
  default     = "10.40.0.0/16"
}

variable "image_tag" {
  description = "ECR image tag deployed on the instance."
  type        = string
  default     = "latest"
}

variable "deletion_protection" {
  description = "Protect the database from accidental deletion."
  type        = bool
  default     = true
}

variable "alarm_email" {
  description = "Optional email subscribed to the operations SNS topic."
  type        = string
  default     = ""
}
