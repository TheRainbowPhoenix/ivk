# IVK HH3 / ExQlem probe

A separate **real ClassPad HH3 ELF** build using the original IVK instruction
generator, generated trampoline assembly, prepare.S, exec.S, _code.S and
_data.S. The graphical IVK application and default CMake build are unchanged.

Run in the gint-docker environment with ClassPad gint installed:

    cd probe
    fxsdk build-cp

The output is IVKProbe.hh3. CI downloads a pinned ExQlem build and runs the
HH3 inside pythonextra-nativetest's synthetic ClassPad OS (no proprietary ROM).
Evidence includes serial.log, report.json, stderr.log, CPU registers and QMP
framebuffer dumps. Upstream IVK assembly emits the instructions in RAM and
executes them; test cases are add, sub, xor, tst, mul.l, addv and movt (Rm=r0).

Serial format:
    IVK: BEGIN engine=upstream-ivk tests=7
    IVK: RUN 0 add
    IVK: RESULT add PASS ret=00000000 rn=0000000d ...
    IVK: PASS 7/7

RUN prints *before* entering the dynamic opcode to pinpoint guest crashes.
The CI serial parser rejects missing, reordered, repeated or failed cases.
MMIO serial relies on ExQlem's test-mode SCIF TDR forwarding with TE=0;
it is not a portable real-hardware serial driver.
