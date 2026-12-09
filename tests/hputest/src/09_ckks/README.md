# N65536 CKKS q0 ModRaise

This standalone case runs the two-component, 20-prime ModRaise stage with the existing application interrupt, DDR, guard and Golden checks. The fixed package is distributed in packages/ckks-modraise.tar.gz on the System-test feature/ckks-bootstrap-real branch. After extracting it to a working directory, build from the Nexus-AM root:

    python3 tests/hputest/scripts/build-pir-psi.py \
        --case 09_01_ckks_modraise --package /path/to/ckks-modraise \
        --package-validator /path/to/hpu_validate_package \
        --cross riscv64-unknown-linux-gnu- --output /path/to/new-build

The importer checks the Producer revision, the canonical NTT output representation and the 40 full limbs. The build compares the linked HPU instruction stream with the package. Real board execution is pending. CtS, EvalMod, StC and end-to-end refresh are outside this stage. The Linux dual-lane ST and its deployment script are in the System-test branch.

## Q43 bootstrapping interval

The full N=65536 real bootstrap runs as a streamed Linux System-test. Nexus-AM additionally provides two fixed bare-metal targets for checking the low-level switch and the signed lift on the same ciphertext as the full test. The native packages are attached to the [Q43 test data release](https://github.com/adamsir32/System-test/releases/tag/q43-real-fixture-v1).

    tar -xzf q43-native.tar.gz
    python3 tests/hputest/scripts/build-pir-psi.py --case 09_02_q43_dense_sparse \
        --package dense_sparse --package-validator /path/to/hpu_validate_package \
        --cross riscv64-unknown-linux-gnu- --output /tmp/q43-switch
    python3 tests/hputest/scripts/build-pir-psi.py --case 09_03_q43_centered_raise \
        --package centered_raise --package-validator /path/to/hpu_validate_package \
        --cross riscv64-unknown-linux-gnu- --output /tmp/q43-lift

The build verified 778 linked instruction words for Q2/P2 and 5,578 for Q2→Q43. Each bare-metal target loads its own fixed input. The full Linux test carries live HPU outputs into subsequent kernels. Hardware execution is pending.

