# rsxkit's shaders, compiled

The 12 shader programs of `lib/rsxkit`, the graphics library of [Salsa64](https://github.com/ricowp81/Salsa64),
which the Nintendo 64 core ([src/n64-core](../../src/n64-core/)) draws with. Their source is in Salsa64's
`lib/rsxkit/shaders`, at the commit pinned in [cores.txt](../../cores.txt).

They are kept here compiled because PSL1GHT's `cgcomp` needs Nvidia's Cg toolkit, which neither a Mac nor
GitHub's machines have. These files are cut out of Salsa64's released program, 0.2.16, unchanged.
Licence: [LICENSE](LICENSE), MIT.

To update: unpack the new release's `EBOOT.BIN` with RPCS3's `--decrypt` option and run
`scripts/n64-core-shaders.py EBOOT.elf third_party/rsxkit-shaders`. The script stops if it doesn't find
the 12 programs in the order it expects.
