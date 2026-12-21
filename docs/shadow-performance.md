# Translucent modifier-volume performance

`volume_tree.hpp` partitions complete face records within each volume. The shader traverses its
preorder tree using escape offsets, rejects distant branches/faces, and retains the original
clip, barycentric coverage and depth tests. Leaves have up to eight faces. Parity is independent
of face order; volumes are still combined with OR. Opaque stencil shadows and transparency sorting
are unchanged. The CPU test compares tree candidates with brute-force coverage at thousands of points.

## Identical-scene verification

For isolated headless tests, `QILIN_VERIFY_VOLUME_BOUNDS=N` checks eight scenes containing translucent
modifier volumes, starting at render N and at least 60 renders apart. Replacement textures are awaited;
the identical source is redrawn with spatial rejection enabled and disabled, and every RGBA byte is
compared. A mismatch stops the run. Readbacks and extra renders perturb timing. Ordinary runs do not
enable this check. `QILIN_SKIP_VOLUME_TESTS=1` bypasses translucent volume tests for cost isolation;
this intentionally changes shadows and is not a gameplay setting.

## Evidence and limits

In an enhanced local build based on v0.20.2, an M1 Pro isolated kitchen replay at 3x/60 reduced
median GPU render time from 8.22 to 4.61 ms and p95 from 13.29 to 6.51 ms (176/178 samples, engine
time 12000–15000 ms, replacement textures enabled). Eight identical-source scenes matched all
13,219,200 RGBA bytes per scene with rejection enabled/disabled. These measurements preceded this
minimal upstream adaptation and are not a fresh benchmark of this branch.

Gameplay review of the combined local performance build was positive for Insectophobia's pipe haze,
damage smoke and water including Pirates Booty. The underlying fog/particle mechanisms were not
instrumented. Specific flooded-kitchen and bathtub checks were not confirmed. The original report
also includes steering jumps near the Hangar/greenhouse; elimination of every jump is not claimed.
The full GPU render test was not run on this machine.
