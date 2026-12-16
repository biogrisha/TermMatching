# Sparse directed term rewriting

**Design proposal** · The graph stores selected terms and the known rewrite
relationships between them. Completion connects terms already in the graph.
Matching reconstructs intermediate terms on demand. The reference search
exhaustively matches within a temporary saturation. The proposed optimization
uses failed matches to decide which rewrites to explore first.

## A motivating example

Suppose the graph contains `a → b → c` and the terms `f(a)` and `f(c)`.
Rewriting inside the argument gives the following two views.

```text
Expanded     f(a) → f(b) → f(c)
Stored       f(a) ───────→ f(c)
```

The stored edge records reachability. It makes no claim about the number
of rule applications. If a rule matches `f(b)`, the matcher must still find
that term by following `a → b` inside `f(a)`. Omitting the intermediate node
is safe only if the matcher can recover that opportunity.

## Terms and nodes

Rules are directed. A bidirectional rule is expressed by supplying both
directions when both are valid rewrite rules. Rewriting may take place at
any position in a term.

Write `s →* t` when zero or more rewrites take `s` to `t`. Two terms belong
to the same strongly connected component (SCC) when each can reach the
other. The graph maintains these components for the relationships discovered
so far. Further rule applications can merge them.

| Record | Contents |
| --- | --- |
| Term | A function symbol and an ordered array of child node IDs. Constants have no children. |
| Node | An SCC containing an array of stored terms and its incoming and outgoing rewrite edges. |
| Structural index | A mapping from a symbol and canonical child IDs to the node that owns that term. |

Two kinds of links serve different purposes. A structural link from `f(a)`
to `a` identifies an argument. A rewrite edge from `a` to `b` records a
transformation. Only rewrite edges participate in SCC detection.

After condensation, rewrite edges form a directed acyclic graph (DAG).
A root has no incoming rewrite edges. A traversal may start at any node.
`Reach(A)` includes `A` and every node reachable along outgoing rewrite
edges. Structural links can still form cycles. For example, mutual
rewriting between `a` and `f(a)` gives a node `N = {a, f(N)}`.

## Completion over stored terms

Completion maintains monotonicity of every function symbol. For any two
stored terms with the same symbol and arity, apply the following rule.

```text
P = f(A₁, …, Aₙ)       Q = f(B₁, …, Bₙ)
Bᵢ ∈ Reach(Aᵢ) for every argument position i
────────────────────────────────────────────
owner(Q) ∈ Reach(owner(P))
```

Arguments are compared in order. If the conclusion already holds, no edge
is needed. If it holds in both directions, the owners belong to one SCC.
Equivalence of the owners alone does not imply equivalence of their children.

### Reference procedure

Run completion after inserting a term or establishing a rewrite. A simple
reference implementation can scan the entire graph in rounds.

1. Collapse rewrite SCCs. Union their term arrays, redirect incident edges,
   and discard duplicate edges and self-loops.
2. Replace child IDs with their canonical representatives. If the same
   structural key now has multiple owners, merge those owners and restart
   at step 1. Merging owners can create new rewrite cycles.
3. Compute reflexive reachability on the current DAG.
4. Compare every ordered pair of stored terms using the rule above.
   Collect missing edges, then insert them together.
5. If any edge was added, return to step 1. Otherwise the graph is complete
   for the current set of stored terms and known rewrites.

No step creates a new term. For a finite set of stored terms this procedure
terminates. Each productive round merges nodes or establishes a previously
absent reachability relation between stored terms. Both changes are monotone.
Applying rules that introduce new terms is a separate process and can
continue indefinitely.

### Why incoming paths matter

Suppose the only compound terms are `f(c)` and `f(d)`.

```text
Before     c → a       b → d
After      c → a ────→ b → d
```

Adding `a → b` makes `d` reachable from `c`. Completion must establish
`f(c) → f(d)` even though neither `f(a)` nor `f(b)` exists. Looking only at
structural parents of the edge endpoints would miss this connection.
The full scan covers all predecessors of `a` and successors of `b`, including
the endpoints themselves.

## Matching and reconstruction

A stored term identifies a family of reachable terms. The matcher explores
that family as required by a pattern. Temporary candidates need no permanent
node. The following examples specify what a matcher must recover.

### A shared reduct

Given `a → c ← b`, the terms `f(a)` and `f(b)` both reach the implicit term
`f(c)`. Neither direction between the two parents follows from this fact.
They are **joinable**. Merging them would lose the direction of rewriting.

For the pattern `p(x, x)` and stored term `p(a, b)`, the same shared reduct
gives the match `p(c, c)` with `x = c`. Each occurrence must admit the same
binding. For `p(f(a), f(b))`, that binding can itself be implicit, namely
`x = f(c)`. Intersecting only the stored node IDs of the two arguments
would miss this second match.

## Rule partition and temporary saturation

Split the directed rules into disjoint sets `R` and `R′`. The design goal is
to put as many rules as possible in `R` while keeping the reachable graph
finite for each input. The remaining rules form `R′`. The reference procedure
takes the partition as given.

The choice depends on interactions between rules. Either `a → b` or
`b → f(a)` alone gives finite reachability from finite ground terms.
Together they generate `a → b → f(a) → f(b) → f(f(a)) → …`. There can be
several equally large choices of `R`.

Define `Sat(t, R) = {u | t →*ᴿ u}`, including `t` itself. For exhaustive
enumeration, assume this set is finite and effectively enumerable. A finite
SCC representation can also encode infinitely many concrete terms. Using
that weaker finiteness condition requires a separate argument that matching
terminates or enumerates every witness fairly.

An **anchor** is a persistent term from which matching can reconstruct
`Sat(t, R)`. Saturations can overlap. For `a → c ← b` in `R`, both contain
`c`, yet `a` and `b` can remain distinct SCCs. The persistent SCC graph
continues to record directed rewrites of whole terms and their subterms.

### Expanding an anchor

1. Reconstruct the temporary saturation of anchor `t` under `R`.
2. For every reachable term, match each left-hand side in `R′` at every
   position. Write a successful witness as `C[lσ]`, where `C` is the enclosing
   term with a hole, `l → r` is the rule, and `σ` is a consistent substitution.
3. Instantiate the right-hand side and restore the context. Retain
   `v = C[rσ]` as an anchor and record `t → v`. At the root, `v = rσ`.
   Keep every distinct result. Defer saturation of each result until needed.
4. Run completion and SCC condensation on the persistent graph. Release
   temporary terms except those already persistent or needed by retained
   results, including their structural children.

For example, take `a → b → c` in `R` and `f(b) → d` in `R′`.

```text
Temporary witness     f(a) → f(b) → d
Persistent edge       f(a) ───────→ d
Inside a context      g(f(a)) ────→ g(d)
```

The matcher can discard `f(b)` and recover it later. If `f(b)` subsequently
becomes persistent, its relationship to `d` must be rediscovered or retained
separately. The shortcut alone says nothing about which intermediate term
enabled the rule.

### Why repeated expansion preserves reachability

Let `S = R ∪ R′`. Read composition from left to right. Every finite rewrite
sequence splits immediately after each `R′` step, leaving a final block of
zero or more `R` steps. Thus

```text
S* = (R* R′)* R*
```

For a starting term `t`, let `Aₙ` be the anchors after round `n` and `Tₙ` the
terms reconstructible from them. These sets describe the semantics even
when the implementation shares nodes or defers reconstruction.

```text
A₀     = {t}
Tₙ     = ⋃ {Sat(a, R) | a ∈ Aₙ}
Aₙ₊₁   = Aₙ ∪ {v | u ∈ Tₙ and u →ᴿ′ v}
```

**Claim.** `Tₙ` contains exactly the terms reachable with at most `n`
applications of `R′` and any number of `R` steps.

**Base case.** `T₀ = Sat(t, R)` covers precisely the derivations using only `R`.

**Inductive step.** A derivation with exactly `n + 1` applications of `R′`
has a last such step `u →ᴿ′ v`. By induction, `u ∈ Tₙ`. Exhaustive matching
therefore retains `v` in the next round. Its saturation recovers the entire
remaining suffix. Shorter derivations remain covered because anchors persist.
Conversely, each new result extends a valid derivation by one `R′` step
and then zero or more `R` steps, which proves soundness.

Consequently, every reachable term is reconstructible after finitely many
rounds. A fair traversal can also discover every finite derivation without
requiring the entire search to terminate. The proof assumes complete matching
and preservation of anchor semantics across merges. It establishes reachability
from the starting term. Recovering all pairwise relations between stored
terms requires considering those terms as starting points too.

## Goal-directed rewriting from failed matches

For a subject `t` and pattern `s`, seek a substitution `σ` such that
`t →* sσ`. During temporary saturation the allowed steps are in `R`.
For a query over the full system the allowed steps are in `S`. Keep that
scope with each goal so a shortcut containing an `R′` step cannot be counted
as an `R`-only derivation.

### Collecting failures

Compare the subject and pattern recursively. When their outer symbols and
arities agree, visit every corresponding pair of children, even after one
fails. **Record each immediate failure and every enclosing pair whose
children failed**, all the way to the root. Preserve the positions and
variable bindings associated with each alternative.

| Failure | Search obligation |
| --- | --- |
| Different ground terms `(l, r)` | Find a directed path from `l` to `r`. |
| Conflicting captures of one variable | Find one common reduct of all captures. Retain every capture position so each affected branch can be reconsidered. |
| A subject and a pattern containing variables | Find a reachable instance of the pattern consistent with the other bindings. |

For a repeated variable, a pair `(a, b)` records two captures. Either or both
may rewrite. With three or more occurrences, pairwise joinability alone
does not guarantee a single shared binding.

```text
Subject     f(g(a), h(b))
Pattern     f(g(c), h(b))

Failures    (a, c)
            (g(a), g(c))
            (f(g(a), h(b)), f(g(c), h(b)))
```

The successful comparison of `h(b)` creates no independent goal. Keeping
the enclosing failures is essential. For example, `f(a) → g(c) → f(b)`
solves `(f(a), f(b))` even if `(a, b)` has no solution.

### Using failures to select rewrites

1. For each failed pair, try rules at the root of the subject. For a capture
   conflict, consider rewrites of every capture.
2. Match each candidate rule's left-hand side using the same failure
   collection procedure. Queue the resulting subgoals and remember which
   rule application depends on them.
3. When a match succeeds, instantiate its right-hand side and resume the
   enclosing goal with the resulting term. Keep temporary `R` work local
   and retain anchor results from `R′` as described above.
4. Share repeated goals with compatible bindings and scope. Revisit waiting
   goals when new subterm paths, SCC merges, or substitutions enable progress.
   A pending recursive goal is not evidence that the match is impossible.

For example, a successful argument may later require rewriting.

```text
Goal       f(a, c) →* f(b, c)
Rules      c → d
           f(a, d) → f(b, c)
```

The initial failures are `(a, b)` and `(f(a, c), f(b, c))`. Matching the
second rule against the enclosing subject generates `(c, d)`. Solving it
enables `f(a, c) → f(a, d) → f(b, c)`. The search discovers why the second
argument matters even though it matched the original target.

The goal graph tracks pending obligations. Structural matches require all
children to succeed under one substitution. Different rule applications
offer alternative derivations. The persistent SCC graph records the
rewrites those derivations establish.

## Correctness criteria and open questions

The reference semantics is ordinary rewriting of ground terms at arbitrary
positions. For a given starting term, compare sparse matching with matching
over every reachable term in the expanded system.

- **Soundness.** Each reported match has a reachable witness and a consistent
  substitution. Each stored rewrite edge represents a valid derivation.
- **Completeness.** Every reachable rule application can be recovered,
  including applications at implicit subterms and bindings that contain
  implicit terms. Equivalent witnesses may share an SCC.
- **Preservation under merging.** Canonicalizing child IDs preserves every
  represented term and all previously established reachability.

The completion procedure establishes the stated invariant over stored
terms. A proof of matching completeness still requires a precise traversal
of implicit terms, including how to revisit stored rewrites inside nested
contexts and how to handle cyclic structural references. A finite rewrite
DAG alone does not guarantee finite reconstruction. For example, the rule
`a → f(a)` permits terms of unbounded depth.

The anchor proof assumes exhaustive matching. Prioritizing failures while
fairly enumerating remaining alternatives preserves that assumption.
Restricting search exclusively to failed pairs needs a separate completeness
proof, especially for alternative bindings after an initial success and
recursive dependencies between goals.
