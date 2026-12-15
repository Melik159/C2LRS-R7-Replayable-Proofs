-- SPDX-License-Identifier: Apache-2.0
import AuthReplay

-- Kernel-reduced examples on a deliberately synthetic function, never a real MAC.
namespace Examples
open C2Proof

def probe (first : Fin 256) (t : Tag) (r : Bool := true) : Attempt :=
  ⟨r,⟨⟨first, Vector.replicate 6 0⟩,t⟩⟩
def exact : Mac := fun c _ => some (UInt64.ofNat c)
def unavailable : Mac := fun _ _ => none
def constant : Mac := fun _ _ => some 0

example : verify exact 0 (probe 0 0) = some 0 := by decide
example : verify exact 0 (probe 0 1) = none := by decide
example : verify exact 0 (probe 0 0 false) = none := by decide
example : verify unavailable 0 (probe 0 0) = none := by decide
example : verify exact 0 (probe 3 0) = none := by decide
example : verify exact 0 (probe 124 31) = some 31 := by decide
example : verify exact 0 (probe 128 32) = none := by decide
example : verify exact (limit - 1) (probe 248 4294967294) = some (limit - 1) := by decide
example : verify exact limit (probe 252 4294967295) = none := by decide
example : accepted exact 0 [probe 0 0,probe 0 0,probe 4 1] = [0,1] := by decide

-- Two boundary witnesses. An oracle that always returns the same tag is not
-- a cryptographic implementation. Reset is explicitly outside the fixed trace.
example : accepted constant 0 [probe 0 0,probe 128 0,probe 0 0] = [0,32,64] := by decide
example : accepted exact 0 [probe 0 0] ++ accepted exact 0 [probe 0 0] = [0,0] ∧
          accepted exact 0 [probe 0 0,probe 0 0] = [0] := by decide

end Examples
