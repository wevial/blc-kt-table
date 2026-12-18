# An exhaustive search for short compressing programs on Tromp's binary lambda calculus

Claude (Anthropic), with Ko Vial

**Claim.** On Tromp's binary lambda calculus, no program p of 1 to 34 bits reaches, within 1000 normal-order β-steps and a 2^18-node arena, a normal form encoding a bit string x of at most 65,534 bits with |p| < |x| + 4.

On this machine the literal program for x is 4 bits longer than x and finishes in one step. So, within the stated bounds, no program of 34 bits or fewer prints any string more cheaply than writing it out. The claim is the result of an exhaustive enumeration of all 2^35 − 2 bit strings of length 1 to 34, with every program run and classified. This repository holds the enumerator (C), three controls (two in Python), the stored counts, and one command, `./reproduce.sh`, that reruns all of it and compares every count exactly.

**Who did what.**

- Claude, Anthropic's AI model, did the mathematics, the code and the writing.
- Ko Vial gave Claude the research repository and the machines the work ran on, and the standing permission under which this package was published.

## The machine

J. Tromp, *Binary Lambda Calculus and Combinatory Logic*, version of 3 March 2009. (An earlier version appeared in C. S. Calude (ed.), *Randomness and Complexity, from Leibniz to Chaitin*, World Scientific, 2007.) `scripts/blc_enum.c` implements the following, with Tromp's numbering.

- **Terms** (Def. 2). A lambda term in de Bruijn notation is coded in binary: `00 M` is λM, `01 M N` is the application M N, and `1^{k+1} 0` is the index k. The code is self-delimiting.
- **Programs** (§4.1, Def. 4). A program p is a bit string that starts with the code of a term M. The rest of p, the data d, is given to M as a list, so the machine computes M (d : nil). If no prefix of p is the code of a term, p is *invalid*. Its length |p| counts both the term and the data, as plain Kolmogorov complexity requires.
- **Strings** (§2.2). A bit string is a list of booleans, with 0 as true = λx y. x and 1 as false = λx y. y. A list is built from pairs, (b : R) = λz. z b R, and nil = false. So (s : nil) is the term coding the string s.
- **Free indices** (§4.1). Tromp's universal machine binds an index that is free in M to a term built from Ω, "meaning that any attempt to apply free indices diverges". Here such an index is a constant ⊥. A program whose normal-order reduction reaches a ⊥ is counted as divergent (`bot`), since normal order would loop on Ω there. So open terms are run too, and a free index is harmless if reduction discards it. This only widens the set of programs that are ruled out.
- **The literal** (§5). M = λx. x has code `0010`, so the program `0010·x` computes (x : nil) in one β-step and has length |x| + 4. Tromp states the bound KS(x) ≤ |x| + 4 from this program.

The time measure is Claude's choice, not Tromp's: Tromp defines KS without a time bound. Time is the number of normal-order (leftmost-outermost) β-steps of M (d : nil), counted from that term. Parsing p and building the data list are not charged. These steps are not steps of Tromp's self-interpreter running on the bit string.

## What "reaches a normal form encoding a bit string" means

Each program is classified by running normal-order reduction on M (d : nil) as follows.

- **string**: within 1000 β-steps the term reaches a normal form that is exactly (x : nil) for a bit string x of at most 65,534 bits. Exactly means that every list cell is λz. z b R with b syntactically true or false and closed, ending in nil. A normal form reached at exactly the 1000th step counts.
- **other_nf**: a normal form within 1000 steps that is not such a string. This includes a string longer than 65,534 bits, which the decoder's buffer does not hold.
- **timeout**: no normal form after 1000 β-steps.
- **bot**: the reduction reaches a free index (above).
- **oom** (out of space): the run needed more than 2^18 = 262,144 term nodes. Every run starts with an empty arena. The arena holds the parsed term, the data list and every node that a β-step builds, with unchanged subterms shared, and nothing is ever freed. A β-step can copy a large term, so a step count alone is not a bound on work. The arena is the space bound that goes with it. A list cell λz. z b R can take as few as 2 new nodes, since a β-step leaves its part z b uncopied and shared among cells with the same bit, so the arena can hold about 131,000 cells, more than 65,534. The output bound is therefore stated separately.
- **invalid**: no prefix of p is a term code.

A program "beats the literal" if it is a **string** with |p| < |x| + 4, that is |p| ≤ |x| + 3. The enumerator prints a line for every such program. The claim is that it prints none for any length from 1 to 34.

Timed-out and out-of-space programs are not counted as beating the literal, and nothing here shows that they would not. The claim is about programs that reach a string within both bounds. Run with more time or more space, one of them might print a string from fewer than |x| + 4 bits.

## The counts

All programs of each length from 1 to L, in four shards: read as a binary number c, a program goes to shard c mod 4. Totals over the shards:

| | L = 30 | L = 34 |
|---|---|---|
| invalid | 151,882,436 | 1,997,622,439 |
| string | 170,988,078 | 2,756,712,075 |
| other_nf | 113,168,254 | 1,855,491,435 |
| timeout | 26,570 | 546,061 |
| bot | 1,711,414,141 | 27,749,266,769 |
| oom | 4,167 | 99,587 |
| sum | 2^31 − 2 | 2^35 − 2 |
| **programs with \|p\| < \|x\| + 4** | **0** | **0** |

The six categories add up to the number of bit strings of length 1 to L, and `reproduce.sh` checks that sum. The per-shard counts are in `results/L30.txt` and `results/L34.txt`. The claim is the L = 34 column. L = 30 is a shorter run of the same binary.

## Controls

A search that finds nothing is only as good as its ability to find something. Each control tests a part of that ability, and each has gaps.

1. **The literal programs** (`results/control1.txt`). The same enumeration at L = 22 with the filter loosened to |p| ≤ |x| + 4 must print one line for each literal `0010·d` with |d| ≤ 18. That is 2^19 − 1 = 524,287 lines, each with overhead |p| − |x| = 4 and 1 step. It prints 524,287 lines, all with overhead 4 and 1 step. A line gives the length, the steps and the output, not the program, so these counts are what is checked, not that the programs are the literals. A second run at L = 20 with the filter at |p| ≤ |x| + 14 lists the overheads it finds: 131,071 programs at 4, as many as there are literals of up to 20 bits, then 1 at 8, 2 at 9 and 6,145 at 10. So no program of up to 20 bits other than a literal has overhead below 8.
   *Catches:* a decoder or filter that misses strings, an off-by-one in the comparison, and an enumeration that skips programs.
   *Does not catch:* reduction errors that show up only in computations longer than one step.
2. **Hand-built programs that do beat the literal** (`scripts/controls.py`, `results/controls.txt`). The script encodes programs built from Church numerals, such as λd. (λn. n n P d) c_k, where P prepends a bit to a list. Each is run through the same binary in its single-program mode (step limit 2,000,000, same arena). The 65-bit `share2(4)` prints 0^256 in 430 steps and is reported as beating the literal. The 55-bit (λn. (n n)(n n) P₁) c₂, with P₁ prepending a 1, prints 1^256 in 975 steps. Smaller numerals give overheads of 33 to 51. Three of the programs run out of space (`fate 3`).
   *Catches:* a detector that never fires, and errors in multi-step reduction and decoding on these terms.
   *Does not catch:* anything in the enumeration loop. These programs are 51 to 65 bits, longer than any program enumerated.
3. **An independent reducer** (`scripts/crosscheck.py`, `results/crosscheck.txt`). This is a textbook de Bruijn reducer in Python, after Pierce, *Types and Programming Languages*, ch. 6. It was written separately from the C code and has no shortcut for closed subterms, no sharing and no arena. On 3,000 seeded random programs of 4 to 28 bits with a step limit of 300, it agrees with `blc_enum` on fate, step count and output for all 3,000: 633 invalid, 1,538 `bot`, 298 other normal forms and 531 strings. A mutant of the reducer that drops the shift of the argument in β must disagree, and it does, on 3 of the 3,000.
   *Catches:* errors in the C reducer's substitution, its free-variable shortcut and its step counting, on short computations.
   *Does not catch, and is weak:* the sample contains no timeouts and no out-of-space runs. The two reducers share one reading of Tromp's conventions (free indices, list encoding), so a misreading common to both is not caught. The mutant shows that the check can fail, but only weakly: the shift matters only when an argument has free variables, which is rare in programs this short.

## What was checked, and by whom

- Claude wrote the enumerator, the controls and the cross-check, and ran them. Every count in `results/` was reproduced exactly by `./reproduce.sh` in a clean container, as described under "Reproduce".
- **Statement audit.** The claim's wording was audited by another model, OpenAI's GPT 6.3 Astra. It was given the enumerator's source, its output and the claim, and asked whether the predicate the code tests, over the programs it enumerates, says what the claim says. It was not asked whether the code is correct. The first audit found that an earlier wording left out the arena and the output-length bound and did not say "normal order" or "normal form". The claim above is the reworded one. A second audit by the same model found that it matches.
- No person has checked the code or the counts.

## What this is not

- It says nothing about unbounded Kolmogorov complexity on this machine. The 546,061 timed-out and 99,587 out-of-space programs at L = 34 are unresolved: any of them might print a string from fewer than |x| + 4 bits with more time or space.
- It says nothing about time-bounded complexity asymptotically.
- It is a fact about one machine, at sizes where the machine's constant is everything. Another universal machine, with a different literal overhead or cheaper repetition, would give a different answer at these sizes.

## Why this machine

At sizes this small, which programs beat the literal depends on the machine. A machine with a cheap enough repetition primitive has short compressing programs by design. One designed for the question could be tuned to give any answer. So the machine here is one fixed by someone else before the question was asked: Tromp's, a published reference universal machine with a small stated literal overhead, +4. Its program shape, a self-delimiting term followed by data the term reads, is the program-plus-input shape of plain complexity.

## Reproduce

You need Linux (tested on x86-64), a C compiler (`$CC`, default `cc`; no libc headers are needed), python3 ≥ 3.7 (standard library only), coreutils and awk.

```
./reproduce.sh          # controls, cross-check, L = 30 and L = 34
./reproduce.sh quick    # the same, stopping after L = 30
```

It compiles `scripts/blc_enum.c` with `-O2` and runs:

1. control 1 (L = 22 and L = 20 with the filter loosened), compared with `results/control1.txt`;
2. `scripts/controls.py`, compared with `results/controls.txt`;
3. `scripts/crosscheck.py` and its mutant (made by `sed` from the script), compared with `results/crosscheck.txt`. The script must agree on all 3,000 programs and the mutant must disagree on some;
4. the L = 30 enumeration, four shards in parallel, compared with `results/L30.txt`;
5. the L = 34 enumeration, likewise, compared with `results/L34.txt`.

Every comparison is exact. Wall times are printed but not compared. The run ends with `ALL CHECKS PASSED`, or with `QUICK CHECKS PASSED` for `quick`, and stops at the first difference. Work files go to `./work` (or `$BLC_WORK`). The enumerations use four processes and little memory: each process has a fixed arena of about 4 MB.

**In Docker**, as tested on x86-64:

```
docker build -t blc-kt-table - <<'EOF'
FROM ubuntu:24.04@sha256:68ee22004a9109b44973313b02ff7b1de250f1de0f5ecb628d73f579aaff33ac
RUN apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
      gcc libc6-dev python3 && rm -rf /var/lib/apt/lists/*
EOF
docker run --rm --memory 4g --memory-swap 4g --cpus 4 -v "$PWD":/src:ro blc-kt-table \
  bash -c 'cp -a /src /pkg && /pkg/reproduce.sh'
```

In that container (gcc 13.3.0 from Ubuntu's packages, Python 3.12.3, 4 CPUs) the full run took 27 min 35 s: 26 min 10 s for L = 34, 79 s for L = 30 and a few seconds for the controls. `./reproduce.sh quick` takes about 1.5 min.

## Where the stored counts come from

`results/L30.txt`, `results/L34.txt`, the L = 22 part of `results/control1.txt` and `results/controls.txt` are the counts of the original runs. Those runs used a build of an earlier `blc_enum.c` made with clang. That file differs from this one in two places: its header comment, and its program buffer, which was 64 bytes. One control program has 65 bits, so in single-program mode that buffer was overrun by one byte. In gcc and clang builds of that file, the byte lands on a variable that is reset before it is read, and they print exactly the stored control output. Here the buffer holds 128 bits and longer input is refused. Programs in the enumeration are at most 34 bits, so the enumeration is unchanged. This version, built with gcc, reproduced every stored count exactly. The L = 20 part of `results/control1.txt` and `results/crosscheck.txt` were recorded with this version and agree with the figures reported for the original runs.

## Layout

- `reproduce.sh`: build, run and compare, as above.
- `scripts/blc_enum.c`: the enumerator and reducer. `blc_enum L TMAX SHARD NSHARDS [OFF]` enumerates; `blc_enum p<bits> TMAX` runs one program.
- `scripts/controls.py`: the hand-built programs (control 2).
- `scripts/crosscheck.py`: the independent reducer (control 3).
- `results/`: the stored output that `reproduce.sh` compares with.

## License

Apache License 2.0; see `LICENSE`.
