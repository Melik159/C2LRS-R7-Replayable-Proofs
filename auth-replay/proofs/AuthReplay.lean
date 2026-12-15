-- SPDX-License-Identifier: Apache-2.0
import Std

/-!
C2LRS — admission of one DATA record, within one session and one direction.
This model uses a closed arithmetic expression instead of the C++ scan.
The external keyed calculation may fail. Its output is compared here, not
assumed to be an authentication verdict. No assumptions on its strength.
-/
namespace C2Proof

abbrev Tag := UInt64
structure Header where
  first : Fin 256
  remaining : Vector UInt8 6
  deriving DecidableEq
structure Packet where
  header : Header
  tag : Tag
  deriving DecidableEq
structure Attempt where
  ready : Bool  -- present, correct direction and eligible session
  pkt : Packet

-- The context (including the direction and session key) is fixed per trace.
abbrev Mac := Nat → Header → Option Tag
abbrev limit : Nat := 4294967295

def residue (h : Header) : Nat := h.first.val / 4
def offset (n : Nat) (h : Header) : Nat := (residue h + 64 - n % 64) % 64
def candidate (n : Nat) (h : Header) : Nat := n + offset n h

def verify (m : Mac) (n : Nat) (a : Attempt) : Option Nat :=
  let c := candidate n a.pkt.header
  if a.ready = true ∧ a.pkt.header.first.val % 4 ≠ 3 ∧
     offset n a.pkt.header < 32 ∧ c < limit ∧
     m c a.pkt.header = some a.pkt.tag then some c
  else none

def advance (m : Mac) (n : Nat) (a : Attempt) : Nat :=
  match verify m n a with
  | none => n
  | some c => c + 1

def run (m : Mac) (n : Nat) : List Attempt → Nat
  | [] => n
  | a :: xs => run m (advance m n a) xs

def accepted (m : Mac) (n : Nat) : List Attempt → List Nat
  | [] => []
  | a :: xs =>
    let tail := accepted m (advance m n a) xs
    match verify m n a with
    | none => tail
    | some c => c :: tail

variable {m : Mac} {n k c d : Nat} {h : Header} {a b : Attempt}

theorem candidate_residue (n : Nat) (h : Header) :
    candidate n h % 64 = residue h := by
  unfold candidate offset residue
  have := h.first.isLt
  omega

theorem unique_candidate (hn : n ≤ c) (hw : c < n + 32)
    (hr : c % 64 = residue h) : c = candidate n h := by
  have hc := candidate_residue n h
  have lo : n ≤ candidate n h := Nat.le_add_right _ _
  have hi : candidate n h < n + 64 :=
    Nat.add_lt_add_left (Nat.mod_lt _ (by decide : 0 < 64)) _
  omega

-- Characterization with a window predicate, independent of the direct formula.
theorem acceptance_iff :
    verify m n a = some c ↔
    a.ready = true ∧ a.pkt.header.first.val % 4 ≠ 3 ∧
    n ≤ c ∧ c < n + 32 ∧ c < limit ∧
    c % 64 = residue a.pkt.header ∧ m c a.pkt.header = some a.pkt.tag := by
  constructor
  · intro ok
    unfold verify at ok
    dsimp only at ok
    split at ok
    · rename_i conditions
      have := Option.some.inj ok
      subst c
      obtain ⟨r,t,w,small,tag⟩ := conditions
      exact ⟨r,t,Nat.le_add_right _ _,Nat.add_lt_add_left w _,small,
        candidate_residue _ _,tag⟩
    · contradiction
  · rintro ⟨r,t,lo,hi,small,res,tag⟩
    have eq := unique_candidate lo hi res
    subst c
    have w : offset n a.pkt.header < 32 :=
      Nat.lt_of_add_lt_add_left hi
    simp [verify, r, t, w, small, tag]

theorem tag_required (ok : verify m n a = some c) :
    m c a.pkt.header = some a.pkt.tag :=
  (acceptance_iff.mp ok).2.2.2.2.2.2

theorem rejected_unchanged (rejected : verify m n a = none) :
    advance m n a = n := by simp [advance, rejected]

theorem accepted_advance (ok : verify m n a = some c) :
    advance m n a = c + 1 := by simp [advance, ok]

theorem monotone (m : Mac) (n : Nat) (a : Attempt) : n ≤ advance m n a := by
  cases hstep : verify m n a with
  | none => simp [rejected_unchanged hstep]
  | some c =>
    rw [accepted_advance hstep]
    exact Nat.le_succ_of_le (acceptance_iff.mp hstep).2.2.1

theorem run_monotone (m : Mac) (n : Nat) (xs : List Attempt) : n ≤ run m n xs := by
  induction xs generalizing n with
  | nil => exact Nat.le_refl n
  | cons a xs ih => exact Nat.le_trans (monotone m n a) (ih _)

theorem run_bounded (m : Mac) (xs : List Attempt) (bound : n ≤ limit) :
    run m n xs ≤ limit := by
  induction xs generalizing n with
  | nil => exact bound
  | cons a xs ih =>
    apply ih
    cases hs : verify m n a with
    | none => rwa [rejected_unchanged hs]
    | some c =>
      rw [accepted_advance hs]
      exact (acceptance_iff.mp hs).2.2.2.2.1

theorem exhausted_rejects (m : Mac) (a : Attempt) : verify m limit a = none := by
  cases he : verify m limit a with
  | none => rfl
  | some c =>
    obtain ⟨_,_,lo,_,hi,_⟩ := acceptance_iff.mp he
    omega

theorem accepted_lower_bound {xs : List Attempt} (hc : c ∈ accepted m n xs) :
    n ≤ c := by
  induction xs generalizing n with
  | nil => simp [accepted] at hc
  | cons a xs ih =>
    cases hs : verify m n a with
    | none =>
      simp only [accepted, hs] at hc
      exact Nat.le_trans (monotone _ _ _) (ih hc)
    | some d =>
      simp only [accepted, hs, List.mem_cons] at hc
      rcases hc with eq | tail
      · subst c
        exact (acceptance_iff.mp hs).2.2.1
      · exact Nat.le_trans (monotone _ _ _) (ih tail)

theorem accepted_strictly_increasing (m : Mac) (n : Nat) (xs : List Attempt) :
    (accepted m n xs).Pairwise (· < ·) := by
  induction xs generalizing n with
  | nil => simp [accepted]
  | cons a xs ih =>
    cases hs : verify m n a with
    | none =>
      simp only [accepted,hs]
      exact ih _
    | some c =>
      simp only [accepted,hs,List.pairwise_cons]
      refine ⟨?_,ih _⟩
      intro d hd
      have lo := accepted_lower_bound hd
      rw [accepted_advance hs] at lo
      exact lo

theorem no_counter_twice (m : Mac) (n : Nat) (xs : List Attempt) :
    (accepted m n xs).Nodup := by
  exact (accepted_strictly_increasing m n xs).imp (fun lt => Nat.ne_of_lt lt)

theorem subsequent_counter_greater {xs : List Attempt}
    (first : verify m n a = some c)
    (later : verify m (run m (advance m n a) xs) b = some d) : c < d := by
  have step := run_monotone m (advance m n a) xs
  have lo := (acceptance_iff.mp later).2.2.1
  rw [accepted_advance first] at step lo
  exact Nat.le_trans step lo

-- A repeated packet means identical authenticated header AND identical tag.
-- No global assumption that a finite tag is injective.
theorem repeated_bytes_require_tag_equality {xs : List Attempt}
    (first : verify m n a = some c)
    (later : verify m (run m (advance m n a) xs) b = some d)
    (same : b.pkt = a.pkt) :
    c + 64 ≤ d ∧ m c a.pkt.header = some a.pkt.tag ∧
                  m d a.pkt.header = some a.pkt.tag := by
  have lt := subsequent_counter_greater first later
  have r1 := (acceptance_iff.mp first).2.2.2.2.2.1
  have r2 := (acceptance_iff.mp later).2.2.2.2.2.1
  have t2 := tag_required later
  rw [same] at r2 t2
  exact ⟨by omega, tag_required first, t2⟩

theorem immediate_duplicate_rejected (first : verify m n a = some c)
    (same : b.pkt = a.pkt) : verify m (advance m n a) b = none := by
  cases hs : verify m (advance m n a) b with
  | none => rfl
  | some d =>
    have gap := (repeated_bytes_require_tag_equality (xs := []) first hs same).1
    have hi := (acceptance_iff.mp hs).2.2.2.1
    rw [accepted_advance first] at hi
    omega

-- A local assumption on this fixed received packet and the current search window.
def NoRepeatTagInWindow (m : Mac) (p : Packet) (c start : Nat) : Prop :=
  ∀ d, start ≤ d → d < start + 32 → d < limit → c + 64 ≤ d →
       d % 64 = residue p.header → m d p.header ≠ some p.tag

theorem duplicate_rejected_if_no_tag_repeat {xs : List Attempt}
    (first : verify m n a = some c) (same : b.pkt = a.pkt)
    (crypto : NoRepeatTagInWindow m a.pkt c (run m (advance m n a) xs)) :
    verify m (run m (advance m n a) xs) b = none := by
  cases hs : verify m (run m (advance m n a) xs) b with
  | none => rfl
  | some d =>
    obtain ⟨gap,_,tag⟩ := repeated_bytes_require_tag_equality first hs same
    obtain ⟨_,_,lo,hi,lim,res,_⟩ := acceptance_iff.mp hs
    rw [same] at res
    exact False.elim (crypto d lo hi lim gap res tag)

theorem changed_tag_same_input_rejected
    (first : verify m n a = some c)
    (hh : b.pkt.header = a.pkt.header) (changed : b.pkt.tag ≠ a.pkt.tag) :
    verify m k b ≠ some c := by
  intro later
  have t := tag_required later
  rw [hh,tag_required first] at t
  exact changed (Option.some.inj t).symm

theorem altered_header_same_tag_requires_collision
    (first : verify m n a = some c) (other : verify m k b = some c)
    (changed : b.pkt.header ≠ a.pkt.header) (same : b.pkt.tag = a.pkt.tag) :
    b.pkt.header ≠ a.pkt.header ∧ m c b.pkt.header = m c a.pkt.header := by
  exact ⟨changed, by rw [tag_required first,tag_required other,same]⟩

/- An issuance history records the legitimate sender's full input and packet
   at time i, for this same session and direction. Equal packets include the tag.
   On receive, a fresh forgery is a valid tag on a full (counter,header) pair
   not previously emitted. This definition never calls the receiver. -/
abbrev Sent := Nat → List (Nat × Packet)

def SenderSound (m : Mac) (sent : Sent) : Prop :=
  ∀ i c p, (c,p) ∈ sent i → m c p.header = some p.tag

def Origin (sent : Sent) (time c : Nat) (p : Packet) : Prop :=
  ∃ i, i < time ∧ (c,p) ∈ sent i

def FreshForgery (m : Mac) (sent : Sent) (time c : Nat) (p : Packet) : Prop :=
  m c p.header = some p.tag ∧
  ¬ ∃ i ∈ List.range time, ∃ e ∈ sent i, e.1 = c ∧ e.2.header = p.header

theorem origin_or_forgery {sent : Sent} (sound : SenderSound m sent)
    (time : Nat) (ok : verify m n a = some c) :
    Origin sent time c a.pkt ∨ FreshForgery m sent time c a.pkt := by
  have tag := tag_required ok
  by_cases prior : ∃ i ∈ List.range time, ∃ e ∈ sent i, e.1 = c ∧ e.2.header = a.pkt.header
  · obtain ⟨i,earlier,⟨d,q⟩,issued,ec,eq⟩ := prior
    change d = c at ec
    change q.header = a.pkt.header at eq
    subst d
    have legitimate := sound i c q issued
    rw [eq, tag] at legitimate
    have tagEq := Option.some.inj legitimate
    have same : q = a.pkt := by
      cases q
      cases a with
      | mk flag pkt =>
        cases pkt
        simp only at eq tagEq
        simp [eq, tagEq]
    exact Or.inl ⟨i,List.mem_range.mp earlier,same ▸ issued⟩
  · exact Or.inr ⟨tag,prior⟩

-- A conditional, trace-local cryptographic hypothesis, not a proof of BLAKE2s.
-- It is over presented bytes and matching counters, without using verify or run.
def NoFreshForgery (m : Mac) (sent : Sent) (xs : List Attempt) : Prop :=
  ∀ (pre : List Attempt) (a : Attempt) (post : List Attempt),
    xs = pre ++ a :: post → ∀ c, c < limit → c % 64 = residue a.pkt.header →
    ¬ FreshForgery m sent pre.length c a.pkt

theorem authenticated_once_per_counter {sent : Sent} {xs : List Attempt}
    (n : Nat) (sound : SenderSound m sent) (security : NoFreshForgery m sent xs) :
    (accepted m n xs).Nodup ∧
    ∀ (pre : List Attempt) (a : Attempt) (post : List Attempt) (c : Nat),
      xs = pre ++ a :: post → verify m (run m n pre) a = some c →
      Origin sent pre.length c a.pkt := by
  refine ⟨no_counter_twice m n xs,?_⟩
  intro pre a post c splitAt ok
  obtain ⟨_,_,_,_,bound,res,_⟩ := acceptance_iff.mp ok
  exact (origin_or_forgery sound pre.length ok).resolve_right
    (security pre a post splitAt c bound res)

end C2Proof
