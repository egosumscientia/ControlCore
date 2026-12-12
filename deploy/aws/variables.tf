variable "aws_region" {
  description = "AWS region for every resource. Keep it close to operators."
  type        = string
  default     = "us-east-1"

  validation {
    condition     = can(regex("^[a-z]{2}-[a-z]+-[0-9]$", var.aws_region))
    error_message = "aws_region must look like us-east-1."
  }
}

variable "availability_zone" {
  description = "Single availability zone for the instance and both EBS volumes."
  type        = string
  default     = "us-east-1a"

  validation {
    condition     = startswith(var.availability_zone, "${var.aws_region}")
    error_message = "availability_zone must belong to aws_region."
  }
}

variable "project" {
  description = "Prefix for AWS resource names."
  type        = string
  default     = "controlcore"

  validation {
    condition     = can(regex("^[a-z0-9][a-z0-9-]{1,18}[a-z0-9]$", var.project))
    error_message = "project must be 3-20 lowercase letters, digits or hyphens."
  }
}

variable "debian_ami_id" {
  description = "Debian 13 (trixie) ARM64 AMI ID. Supplied explicitly so validation never calls AWS."
  type        = string

  validation {
    condition     = can(regex("^ami-[0-9a-f]{8,17}$", var.debian_ami_id))
    error_message = "debian_ami_id must be a valid AMI identifier."
  }
}

variable "instance_type" {
  description = "Graviton instance for the single ControlCore host."
  type        = string
  default     = "t4g.small"

  validation {
    condition     = can(regex("^[a-z0-9]*g[a-z0-9]*\\.[a-z0-9]+$", var.instance_type))
    error_message = "instance_type must be an ARM64 Graviton type (for example t4g.small)."
  }
}

variable "system_volume_size_gb" {
  description = "Root EBS volume size in GiB (operating system and container images)."
  type        = number
  default     = 30

  validation {
    condition     = var.system_volume_size_gb >= 20 && var.system_volume_size_gb <= 500
    error_message = "system_volume_size_gb must be between 20 and 500."
  }
}

variable "data_volume_size_gb" {
  description = "Persistent data EBS volume size in GiB (PostgreSQL, archives, Prometheus, backups)."
  type        = number
  default     = 50

  validation {
    condition     = var.data_volume_size_gb >= 20 && var.data_volume_size_gb <= 2000
    error_message = "data_volume_size_gb must be between 20 and 2000."
  }
}

variable "kms_key_arn" {
  description = "Optional customer-managed KMS key for EBS encryption. Empty uses the AWS-managed key."
  type        = string
  default     = ""

  validation {
    condition     = var.kms_key_arn == "" || can(regex("^arn:aws:kms:[a-z0-9-]+:[0-9]{12}:key/.+$", var.kms_key_arn))
    error_message = "kms_key_arn must be empty or a valid KMS key ARN."
  }
}

variable "vpc_cidr" {
  description = "VPC CIDR. One public subnet is carved from it."
  type        = string
  default     = "10.40.0.0/16"

  validation {
    condition     = can(cidrhost(var.vpc_cidr, 0))
    error_message = "vpc_cidr must be a valid IPv4 CIDR."
  }
}

variable "public_subnet_cidr" {
  description = "Public subnet CIDR used by the instance. It must be inside vpc_cidr."
  type        = string
  default     = "10.40.10.0/24"

  validation {
    condition     = can(cidrhost(var.public_subnet_cidr, 0))
    error_message = "public_subnet_cidr must be a valid IPv4 CIDR."
  }
}

variable "domain_name" {
  description = "Public DNS name for Caddy HTTPS. Empty leaves HTTPS unconfigured; Ansible refuses to deploy without it."
  type        = string
  default     = ""

  validation {
    condition     = var.domain_name == "" || can(regex("^[a-z0-9]([a-z0-9-]*[a-z0-9])?(\\.[a-z0-9]([a-z0-9-]*[a-z0-9])?)+$", var.domain_name))
    error_message = "domain_name must be empty or a lowercase DNS name."
  }
}

variable "image_tag" {
  description = "Immutable ECR image tag that Ansible deploys. Required; avoid floating tags."
  type        = string

  validation {
    condition     = can(regex("^[A-Za-z0-9_][A-Za-z0-9_.-]{0,127}$", var.image_tag)) && var.image_tag != "latest"
    error_message = "image_tag must be a valid, non-floating Docker tag."
  }
}

variable "backup_retention_days" {
  description = "S3 lifecycle expiration for logical PostgreSQL backups."
  type        = number
  default     = 365

  validation {
    condition     = var.backup_retention_days >= 7 && var.backup_retention_days <= 3650
    error_message = "backup_retention_days must be between 7 and 3650."
  }
}
