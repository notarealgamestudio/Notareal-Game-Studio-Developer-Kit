#!/usr/bin/env python3
"""N64 harness setup. The N64 core (ParaLLEl N64 with the angrylion software RDP and cxd4 LLE RSP) is one of
the consoles provisioned by tools/emusetup.py, so this command is the N64-only form of it:

    python3 tools/n64setup.py            # provision the N64 harness
    python3 tools/n64setup.py --check    # is it ready?
"""
import os, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import emusetup

if __name__ == '__main__':
    sys.exit(emusetup.main(['--platform', 'n64'] + sys.argv[1:]))
