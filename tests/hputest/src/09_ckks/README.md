# N65536 CKKS q0 ModRaise

This standalone case runs the two-component, 20-prime ModRaise stage with the existing application interrupt, DDR, guard and Golden checks. The fixed package is distributed in packages/ckks-modraise.tar.gz on the System-test feature/ckks-bootstrap-real branch. After extracting it to a working directory, build from the Nexus-AM root:

    python3 tests/hputest/scripts/build-pir-psi.py \
        --case 09_01_ckks_modraise --package /path/to/ckks-modraise \
        --package-validator /path/to/hpu_validate_package \
        --cross riscv64-unknown-linux-gnu- --output /path/to/new-build

The importer checks the Producer revision, the canonical NTT output representation and the 40 full limbs. The build compares the linked HPU instruction stream with the package. Real board execution is pending. CtS, EvalMod, StC and end-to-end refresh are outside this stage. The Linux dual-lane ST and its deployment script are in the System-test branch.

## Q43 bootstrapping interval

The full N=65536 real bootstrap runs in the Linux System-test and has a streamed bare-metal target below. Nexus-AM also provides two fixed bare-metal targets for checking the low-level switch and the signed lift on the same ciphertext as the full test. The native packages are attached to the [Q43 test data release](https://github.com/adamsir32/System-test/releases/tag/q43-real-fixture-v1).

    tar -xzf q43-native.tar.gz
    python3 tests/hputest/scripts/build-pir-psi.py --case 09_02_q43_dense_sparse \
        --package dense_sparse --package-validator /path/to/hpu_validate_package \
        --cross riscv64-unknown-linux-gnu- --output /tmp/q43-switch
    python3 tests/hputest/scripts/build-pir-psi.py --case 09_03_q43_centered_raise \
        --package centered_raise --package-validator /path/to/hpu_validate_package \
        --cross riscv64-unknown-linux-gnu- --output /tmp/q43-lift

The build verified 778 linked instruction words for Q2/P2 and 5,578 for Q2→Q43. Each bare-metal target loads its own fixed input. The full Linux test carries live HPU outputs into subsequent kernels. Hardware execution is pending.


### Full Nexus-AM bootstrap with a debugger

`09_04_q43_bootstrap` executes all 160 kernels on the HPU. Use the Linux System-test for normal board acceptance. The optional native target uses the same 2,100 tiles on a single hart. The development host holds the image and scratch data, stages each bounded window via a GDB remote connection, checks read-only regions and the guard, and compares 12 Golden checkpoints. The native target configures the DDR window, issues the fixed instruction words, and checks the HPU completion interrupt and fault status. The host does no ciphertext arithmetic.

Obtain the [System-test CKKS branch](https://github.com/adamsir32/System-test/tree/feature/ckks-bootstrap-real) and prepare its fixed data with `sh scripts/fetch_q43.sh` from that checkout, or reuse its populated `build/q43`. From the Nexus-AM root run:

    export CROSS_COMPILE=riscv64-unknown-linux-gnu-
    sh tests/hputest/scripts/build-q43-stream.sh /path/to/System-test /path/to/System-test/build/q43 /tmp/q43-am
    riscv64-unknown-linux-gnu-gdb /tmp/q43-am/09_04_q43_bootstrap.elf

On a compatible board with a debug probe, use the normal target initialization and image-loading procedure. Set a hardware breakpoint at `q43_exchange` before running the ELF, then use the following at the first stop. The debugger needs Python and read/write access to physical target RAM while the hart is halted. Run from a writable development-host directory for the per-run scratch file.

    source tests/hputest/scripts/q43_gdb.py
    q43-run /path/to/System-test/build/q43 /tmp/q43-am/q43_host_stream.so /tmp/q43-new-output.bin
    continue

The program area, control words and command buffer are ELF symbols. The test uses the same 0x87000000 HPU DDR window base as the existing native applications. A clean build linked all 1,303 distinct dispatched instruction words from the fixed tiles. The largest tile uses 6,542 of the target's 8,192 command slots. The native debug transport, IRQ and end-to-end hardware run are NOT RUN. The full Linux delivery does not require a debugger.
