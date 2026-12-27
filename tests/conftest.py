"""What lotus's tests start from (flowerbox/docs/testing.md)."""

import pytest


@pytest.fixture
def baseline():
    """Wet only, one echo 200 ms later (Space and Decay down), full treble,
    level at noon (0 dB)."""
    return {"fx": "on", "order": "bloom", "tap": "a",
            "level": 0.5, "mix": 1.0, "decay": 0.0, "space": 0.0, "time": 0.5, "tone": 1.0}
