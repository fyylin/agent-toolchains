# Design Notes

## Core Design Principles

### 1. Uniform tool contract

Every tool implements the same public shape:

- `name()`
- `description()`
- `category()`
- `schema()`
- `execute(params)`

This keeps registration, discovery, model integration, and execution on a single path.

### 2. CLI and library share the same execution core

The CLI is intentionally thin.
It parses arguments, calls `ToolExecutor`, and prints the result.
That keeps library mode and CLI mode behavior aligned.

### 3. Model-facing schemas are first-class

The registry can generate:

- Anthropic-style tool descriptors
- current OpenAI `tools` descriptors
- plain text descriptions when needed

This matters because the project is intended to act as a reusable Agent tool layer, not just a local utility binary.

### 4. Honest failure behavior

A tool should either:

- succeed and return a real payload, or
- fail with a controlled error

The project is explicitly moving away from old patterns where host-command failures were reported as fake success.

## Architecture

```text
CLI / host application
        |
        v
  ToolExecutor
        |
        v
  ToolRegistry
        |
        v
     ITool
```

## Current Practical Design Boundaries

- base filesystem / text / system tools are generally stronger than host-dependent tools
- external tools are intentionally host-bounded rather than universally guaranteed
- stateful tools that matter to CLI workflows must persist across separate process invocations
- Windows UTF-8 / Chinese handling is a design requirement, not a cosmetic extra

## What This Design Optimizes For

- reuse across multiple agent runtimes
- model-facing discoverability
- stable contracts for tool execution
- the ability to replace thin implementations later without changing the public interface

## What It Does Not Try to Do Yet

- ship a full agent orchestrator
- ship a full permission policy system for every deployment
- guarantee identical capability across all operating systems and host setups
- hide environment boundaries behind inflated marketing claims

## Historical Note

Older design documents in this repository may refer to earlier tool counts and earlier expansion phases. Treat this file, the README, and the runtime discovery commands as the current source of truth.
