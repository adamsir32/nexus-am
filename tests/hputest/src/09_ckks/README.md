# N65536 CKKS q0 ModRaise

This standalone case runs the two-component, 20-prime ModRaise stage with the existing application interrupt, DDR, guard and Golden checks. The fixed package is distributed in packages/ckks-modraise.tar.gz on the System-test feature/ckks-bootstrap-real branch. After extracting it to a working directory, build from the Nexus-AM root:

    python3 tests/hputest/scripts/build-pir-psi.py \
        --case 09_01_ckks_modraise --package /path/to/ckks-modraise \
        --package-validator /path/to/hpu_validate_package \
        --cross riscv64-unknown-linux-gnu- --output /path/to/new-build

The importer checks the Producer revision, the canonical NTT output representation and the 40 full limbs. The build compares the linked HPU instruction stream with the package. Real board execution is pending. CtS, EvalMod, StC and end-to-end refresh are outside this stage. The Linux dual-lane ST and its deployment script are in the System-test branch.
