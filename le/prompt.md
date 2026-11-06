I am writing an emulator for the i386 instruction set. It will support a very basic 32-bit environment that may omit certain features such as address size overrides, segment overrides, far calls, and system instructions.

My objective is to write a excercizer program that tests the most sensitive parts of the design with no assumption of a working operating system. I want you to write them in small groups incrementally (as I ask for them) so that I can build gradually. One large test program would take too long to verify.

Here are some preferences and requests:
- Write in NASM syntax with the assumption that code is being assembled as a flat binary.

- Don't access memory not defined in the code itself.

- Test flags heavily and also cite what flags an instruction being tested modifies so that I can verify manually against the official specifications.
  - Consider using the `set` family

- Focus on branching, data moves, basic arithmetic, procedure calling, and complex addressing modes covering the basic forms but not necessarily every possible register or displacement. Try things like disp32, disp8, and no displacement addressing modes using the SIB byte.

- Don't use self-modifying code.
- Do not use floating point, SIMD, or anything that the basic i386 instruction set didn't have. Remember: i386 *ONLY*.

- No segment override prefixes for now. No address size override.

- Tests should always end with the execution of HLT.

- This is a very important part: do not worry about the result of the code, as long as there are no errors in it that prevent the code from finishing at that result. I will look at the general purpose registers after executing it on a mature emulator.

For this prompt, just generate a few short test samples.