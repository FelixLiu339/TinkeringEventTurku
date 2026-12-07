#!/usr/bin/env python3
# Draws the diagrams in docs/images/ (hardware, screen flow, button events, code
# structure, battle-theme piano roll). The piano roll is read from
# StudyBuddy/src/audio/Tunes.cpp, so run this again after changing the tune:
#   python3 tools/diagrams/make-diagrams.py
import os, sys
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
if len(sys.argv) < 3:
    sys.argv[1:] = [os.path.join(ROOT, "docs", "images"), os.path.join(ROOT, "StudyBuddy", "src", "audio", "Tunes.cpp")]
