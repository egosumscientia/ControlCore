mock_provider "aws" {
  mock_data "aws_iam_policy_document" {
    defaults = {
      json = "{\"Version\":\"2012-10-17\",\"Statement\":[]}"
    }
  }
}

mock_provider "random" {
  mock_resource "random_password" {
    defaults = {
      result = "offline-validation-placeholder"
    }
  }
}

variables {
  aws_region        = "us-east-1"
  availability_zone = "us-east-1a"
  project           = "controlcore"
  debian_ami_id     = "ami-0123456789abcdef0"
  domain_name       = "controlcore.example.com"
  image_tag         = "v0.1.0"
}

run "economical_single_host_plan" {
  command = plan

  assert {
    condition     = length(aws_subnet.public.cidr_block) > 0
    error_message = "A public subnet must be planned."
  }

  assert {
    condition     = aws_instance.api.metadata_options[0].http_tokens == "required"
    error_message = "IMDSv2 must be required."
  }

  assert {
    condition     = aws_instance.api.metadata_options[0].http_put_response_hop_limit == 1
    error_message = "IMDS hop limit must be 1 for containers."
  }

  assert {
    condition     = aws_instance.api.root_block_device[0].encrypted
    error_message = "The system volume must be encrypted."
  }

  assert {
    condition     = aws_instance.api.root_block_device[0].volume_type == "gp3"
    error_message = "The system volume must be gp3."
  }

  assert {
    condition     = aws_ebs_volume.data.encrypted
    error_message = "The persistent data volume must be encrypted."
  }

  assert {
    condition     = aws_ebs_volume.data.type == "gp3"
    error_message = "The persistent data volume must be gp3."
  }

  assert {
    condition     = aws_ebs_volume.data.size == 50
    error_message = "The data volume must honour data_volume_size_gb."
  }

  assert {
    condition     = aws_volume_attachment.data.device_name == "/dev/sdf"
    error_message = "The data volume must attach on the documented device name."
  }

  assert {
    condition     = aws_eip.api.domain == "vpc"
    error_message = "The Elastic IP must be a VPC address."
  }

  assert {
    condition = alltrue([
      for rule in aws_security_group.instance.ingress : rule.from_port != 22
    ])
    error_message = "No SSH ingress is allowed."
  }

  assert {
    condition = alltrue([
      for rule in aws_security_group.instance.ingress : contains([80, 443], rule.from_port)
    ])
    error_message = "Only HTTP and HTTPS may be exposed."
  }

  assert {
    condition     = aws_s3_bucket_public_access_block.backups.restrict_public_buckets
    error_message = "Backup bucket public access must remain blocked."
  }

  assert {
    condition = alltrue([
      for rule in aws_s3_bucket_server_side_encryption_configuration.backups.rule :
      alltrue([
        for encryption in rule.apply_server_side_encryption_by_default :
        encryption.sse_algorithm == "AES256"
      ])
    ])
    error_message = "Backups must be encrypted at rest."
  }

  assert {
    condition     = aws_instance.api.instance_initiated_shutdown_behavior == "stop"
    error_message = "Instance-initiated shutdown must stop, not terminate, the host."
  }
}

run "rejects_invalid_ami" {
  command = plan

  variables {
    debian_ami_id = "debian-trixie"
  }

  expect_failures = [var.debian_ami_id]
}

run "rejects_az_outside_region" {
  command = plan

  variables {
    availability_zone = "eu-west-1a"
  }

  expect_failures = [var.availability_zone]
}

run "rejects_small_data_volume" {
  command = plan

  variables {
    data_volume_size_gb = 10
  }

  expect_failures = [var.data_volume_size_gb]
}

run "rejects_non_graviton_instance" {
  command = plan

  variables {
    instance_type = "t3.small"
  }

  expect_failures = [var.instance_type]
}

run "rejects_floating_image_tag" {
  command = plan

  variables {
    image_tag = "latest"
  }

  expect_failures = [var.image_tag]
}

run "rejects_insecure_domain" {
  command = plan

  variables {
    domain_name = "ControlCore Example"
  }

  expect_failures = [var.domain_name]
}
