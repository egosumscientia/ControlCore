import os
import sys
from pathlib import Path

# Tests drive history capture explicitly; long-lived sampler threads would make
# fixtures non-deterministic and slower.
os.environ.setdefault("CONTROLCORE_HISTORY_AUTOSTART", "0")

API_DIR = Path(__file__).resolve().parent.parent
if str(API_DIR) not in sys.path:
    sys.path.insert(0, str(API_DIR))
