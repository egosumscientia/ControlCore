import os
import sys
import tempfile
from pathlib import Path

# Tests drive history capture explicitly; long-lived sampler threads would make
# fixtures non-deterministic and slower.
os.environ.setdefault("CONTROLCORE_HISTORY_AUTOSTART", "0")
# Explicit test-only local accounts; production must provide its own secrets.
os.environ.setdefault("CONTROLCORE_ADMIN_PASSWORD", "admin-local")
os.environ.setdefault("CONTROLCORE_TECHNICIAN_PASSWORD", "technician-local")
os.environ.setdefault("CONTROLCORE_OPERATOR_PASSWORD", "operator-local")
os.environ.setdefault(
    "CONTROLCORE_HISTORY_GAP_SPOOL",
    str(Path(tempfile.mkdtemp(prefix="controlcore-tests-")) / "gaps.jsonl"),
)

API_DIR = Path(__file__).resolve().parent.parent
if str(API_DIR) not in sys.path:
    sys.path.insert(0, str(API_DIR))
from extension_build import verify_extension as _verify_extension  # noqa: E402

_verify_extension()
