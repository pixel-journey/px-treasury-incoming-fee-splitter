# Fee split that must sum to 10000 bps

> **Domain:** treasury fee splitter  
> **Sources:** [SOURCES.md](SOURCES.md)  
> **Catalog:** `px-contract-examples-vault` (private; not this public course)

A leg of `0` next to `10000` looks exact to the gap check and is still refused. An amount of `10` split `3333` / `3333` / `3334` pays `3`, `3`, and `4`. [ZERO-LEG.md](ZERO-LEG.md).

**Goal:** A fee-split configuration is refused unless the legs sum to **exactly 10000** basis points. Allocation still sums to the input after per-leg floors (remainder on the last leg).

**Code under test:** `npm test` (unit + sequential composition).

**Build record, not this course:** a private compiler tree `pxsplit` produced wasm SHA256 `a76fc2f8a93ff5e92f907ca04016df2a2c11eae049b62a1463236e217c345dc9`. Audit 0 errors / 1 warning. That tree is not public and is **not deployed**. It does not transfer tokens. The course is the TypeScript under `npm test`.

**Network docs:** [docs.wax.io](https://docs.wax.io/). **Token shape:** [eosio.token](https://github.com/eosio/eosio.contracts). **Shared bps helper:** [px-invariant-kit](https://github.com/pixel-journey/px-invariant-kit).

## Learning materials

| Doc | Role |
| --- | --- |
| [EDUCATION.md](EDUCATION.md) | Beginner → masterclass |
| [WORKED-EXAMPLES.md](WORKED-EXAMPLES.md) | Exact splits, dust-to-last-leg, sequential desk |
| [TIPS.md](TIPS.md) | Config design, 128-bit multiply, notify hygiene |
| [SECURITY.md](SECURITY.md) | Config and allocation attacks |
| [SOURCES.md](SOURCES.md) | Official docs + production mirror |

## Composition

`split.composition.test.ts` runs a fee desk: several intakes accumulate per leg, and `sum(leg balances) === total accepted`. Wrong symbol and zero amount leave balances unchanged. Dust (`1n`) still lands on the last leg so conservation holds.

## What is true (executed)

Config symbol `WAX`, legs 7000 / 2000 / 1000.

| Rule | Result |
| --- | --- |
| Sum ≠ 10000 / duplicate `to` / 0 bps leg | refused |
| `allocate(10000n)` | 7000, 2000, 1000 |
| Any allocate | outputs sum to input; last leg gets remainder after floors |
| Wrong symbol / zero amount on accept | refused; desk unchanged |
| Sequential intakes | balances sum to total in |

## Layered path

```
assertConfig + allocate + acceptTransfer   [tested TS]
setconfig + preview                        [C++ mirror; no token move]
    → on_notify / token precision          [not shipped]
```

## Related

- [px-treasury-linear-cliff-vesting](https://github.com/pixel-journey/px-treasury-linear-cliff-vesting)
- [px-token-dust-truncation-visualizer](https://github.com/pixel-journey/px-token-dust-truncation-visualizer)

```bash
npm test
```

MIT — Pixel Journey


## C++ Smart Contract (`contracts/src/px_fee_splitter.cpp`)

This repository now includes a compiling Antelope / WAX C++17 contract (`px_fee_splitter`) built deterministically in CI via `waxteam/cdt:v5.0.3wax02-v4.1.0`.

- **Status**: Educational example — not deployed on WAX mainnet and not audited.

### Actions & Conservation Invariant

- `configure(token_contract, token_symbol, legs, paused)`: Validates 1–8 unique recipients, rejects self-loops (`recipient != get_self()`), and requires `sum(legs.bps) == 10000`.
- `on_transfer`: Verifies `get_first_receiver() == cfg.token_contract`, computes legs `0..n-2` with `__uint128_t` floor division `(total * bps) / 10000`, and assigns `total - distributed` to the final leg so `sum(payouts) == quantity.amount` holds with zero stranded dust. Skips inline transfers for `0`-unit dust legs on tiny incoming amounts.

### Common Misconceptions

- **"Flooring every leg is fine because the remainder is tiny."** Over thousands of micro-payments, stranded remainders accumulate in the splitter with no accounting owner. Assigning the remainder to the final leg (or an explicit treasury leg) guarantees exact conservation.
- **"Self-forwarding to `get_self()` is harmless."** Forwarding to `get_self()` either loops or silently drops notifications due to `from == get_self()`. Always reject `recipient == get_self()` at configuration time.

### Security & Risks

- **Inline action fan-out**: Capping `MAX_LEGS = 8` bounds CPU execution time and prevents an admin misconfiguration from exceeding the transaction CPU deadline.
- **Recipient RAM**: If a recipient account has never opened a balance row for `token_symbol`, the splitter pays RAM on the first transfer to that recipient.

### Read More

- [WAX Developer Docs — Smart Contracts](https://docs.wax.io/build/dapp-development/smart-contract-quickstart/)
- [Antelope Inline Actions](https://docs.antelope.io/)
