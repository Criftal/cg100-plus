# Licences

CG100+ and the add-in base (everything here unless a file or folder says otherwise) are free software under the
**GNU Lesser General Public License v3.0 or later** (COPYING.LESSER, which builds on COPYING, the GPL v3).

Exceptions:
- `lib/tlb/` is copied from CGDoom's CG100 port (Sasha Cheparukhin) and stays under its own licence, **GPL-2.0**
  (see the file headers).
- `cgos/assets/` holds reproductions of CASIO's OS artwork (HOME icons, tabs, status bar pieces), and many files under
  `cgos/tests/` are screenshots of CASIO's OS taken for pixel comparison. They are © CASIO COMPUTER CO., LTD. and are
  **not** covered by the LGPL. They're here so CG100+ can match the real calculator.
- The OS fonts are not included: CG100+ reads them from the calculator's own flash at run time. The simulator needs
  your own OS image (`CG100_OS=path/to/os-2.20.bin`), which is not included either.
- `badapple/` plays the Bad Apple!! video (ZUN / Alstroemeria Records / Anira); the video data is not included.

CASIO, fx-CG100, ClassWiz and Graph Math+ are trademarks of CASIO COMPUTER CO., LTD. This project is not affiliated
with or endorsed by CASIO.
