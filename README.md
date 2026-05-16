# Non-Relational Database in C

A Non-Relational database written in C

## Setup

Requires `git`, `make`, and `gcc` on PATH.

```sh
./setup.sh
```

The bootstrap script clones the vendored deps (cJSON, Unity, utf8proc) into
`include/` at pinned commits, builds `libutf8proc.a`, and runs a smoke test
against `test_memory_alloc` to verify the toolchain. Re-runs are idempotent —
deps already present are skipped.

## Running tests

Each test is built (and the binary placed alongside its source) by name via
Make:

```sh
make test_segment
make test_query_compile
make test_db_index
# ... etc
```

## Design

### What it is

A document database optimized for read-heavy workloads on append-only data.
Documents are JSON; fields are tokenized and inverted into per-field term
indexes. Queries are a JSON DSL supporting `term`, `match`, `match_phrase`,
and `bool` composition (`must` / `should` / `must_not`).

### Why C

Top priority is read latency. C gives precise control over memory layout,
cache behavior, and allocation patterns. The cost is reduced safety relative
to higher-level languages; the codebase compensates by enforcing strict
memory-ownership conventions (below) and using purpose-built data structures
rather than a general-purpose collections library.

### Memory: two worlds, never mixed

Every data structure is either arena-owned or std-owned. Arena variants
(`vec_arena`, `hash_m_arena`, etc.) have no individual free functions; the
arena manager owns everything and is reset or destroyed as a unit. Std
variants use malloc / free with explicit deep and shallow destructors. Mixing
the two inside a single struct is forbidden — destruction would require two
distinct strategies and the ownership story becomes ambiguous.

The arena lifecycle is one segment-flush cycle: a worker accumulates a batch
of documents into its arena, flushes a segment to disk, then resets and
starts over. No cross-worker sharing during indexing. This eliminates the
contention and per-object allocator overhead typical of per-document malloc,
and replaces per-object lifetime tracking with a single bulk reset.

### Cache layout

Hot data structures store values inline rather than as pointers, so iteration
walks contiguous memory. The internal string type carries its length
alongside the bytes so length queries are O(1) and serialization avoids
`strlen`. Strings remain null-terminated, so they can also feed plain C
string APIs (`printf %s`, `strcmp`, etc.) without copying.

### Segments

The index is a collection of immutable segments. Each segment is a flat byte
buffer (no struct tree) mmap'd from disk; navigation is by offset arithmetic
via accessor functions. Term dictionaries are finite-state transducers (FSTs)
embedded inline in the buffer — compact, prefix-aware, and shared between
index and query code.

Postings carry skip tables so seek-by-doc-id during iterator advance is
sub-linear rather than a full scan.

Doc IDs are per-segment positional indices, not global identifiers.
User-facing document identity (`_id`) is a regular indexed field. This
decouples indexing parallelism from a global sequence and keeps per-segment
data structures simple; cross-segment ranking and dedup live in a layer
above.

### Worker model

A central orchestrator owns two worker pools — one for ingestion, one for
query — and the shared mmap'd segment list. Each worker is autonomous: it
pops work off its queue and runs the full pipeline on its own thread with no
per-request coordination. A low-priority heartbeat thread scales the
indexing pool up when the queue grows and reaps idle workers when it
shrinks.

Ingestion and query queues are independent, so query latency is decoupled
from ingest backpressure.

### Query: parse → compile → execute

The DSL JSON is first parsed into a typed node tree that knows nothing about
segment bytes. The tree is then compiled, per segment, into an iterator tree
(term iterators at the leaves; and / or / not / phrase composites for boolean
and phrase logic). Iterators expose a uniform `advance(target)` interface
that walks postings in sorted doc-id order.

This three-stage layering keeps each concern in one place: the parser
depends only on the DSL, the iterator types depend only on segment bytes,
and the compiler bridges the two. A single parsed tree can be evaluated
against many segments without re-parsing.

The analysis chain — tokenization plus filters — runs identically at index
time and at query time. Sharing this code is non-negotiable: if the chains
drift, the same term can be written one way to disk and queried a different
way, and matches silently disappear.

### What's deliberately not here yet

- No network layer; index and query are in-process function calls.
- No scoring (BM25, tf-idf). The boolean `should` clause is currently used
  only for filtering, not ranking.
- No segment merging. A tiered merge policy is on the roadmap.
- No deletes. Append-only.

## Repo layout

- `src/` — sources, organized by subsystem (`utils/`, `memory alloc/`,
  `input/`, `index/`, `segment/`, `query/`, `db/`)
- `tests/` — Unity-based unit tests; subdirectory structure mirrors `src/`
- `include/` — vendored third-party deps (gitignored; restored by `setup.sh`)
- `Makefile` — per-target build commands
- `.vscode/` — IDE configs (use `${workspaceFolder}` placeholders, portable
  across machines)
