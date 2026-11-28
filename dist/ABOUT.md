# Starlane 0.1, built

This is the built package of Starlane 0.1, made by `make package` from
this repository: the source as of commit 49a3204, the commit before the
one that last updated this folder.

- `starlane-0.1.ddev`: the package for DOSDev. In DOSDev: Modules > Add
  a package, pick this file, then type `STARLANE` in the Workbench, or
  find Starlane under Games in the DOS Toolkit. It holds `STARLANE.EXE`
  (for the PC's hardware, on E:\BIN), the manual and the licence (Docs),
  and the source (Docs > sources).
- `SHA256SUMS`: its checksum, to check a download:
  `sha256sum -c SHA256SUMS`.

The package is reproducible: `make package` from that commit gives the
same bytes. To build it yourself, see `README.md` at the top of the
repository.
