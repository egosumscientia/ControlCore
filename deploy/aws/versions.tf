terraform {
  required_version = ">= 1.9.0, < 2.0.0"

  required_providers {
    aws = {
      source  = "hashicorp/aws"
      version = "= 5.100.0"
    }
    random = {
      source  = "hashicorp/random"
      version = "= 3.9.1"
    }
  }
}

provider "aws" {
  region = var.aws_region

  # Offline preparation guard. These flags avoid provider-side identity,
  # metadata and region lookups while this module is validated without AWS
  # credentials. They do not disable authentication for real API calls.
  skip_credentials_validation = true
  skip_requesting_account_id  = true
  skip_metadata_api_check     = true
  skip_region_validation      = true

  default_tags {
    tags = {
      Project   = var.project
      ManagedBy = "terraform"
      Component = "controlcore"
    }
  }
}
