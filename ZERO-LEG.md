# A zero leg can look exact. The last third of 10 is 4, not 3.

`isExactBps` accepts a leg of `0` next to a leg of `10000`. The sum is `10000` and the gap is `0`. `assertConfig` still refuses that leg. A configured leg must be from `1` to `10000`.

On a legal split of `3333`, `3333`, and `3334`, an amount of `10` does not follow those floors all the way:

| Leg | Basis points | Own floor of `10` | Amount received |
| --- | --- | --- | --- |
| first | `3333` | `3` | `3` |
| second | `3333` | `3` | `3` |
| last | `3334` | `3` | `4` |

The last leg is paid the leftover unit so the three amounts still add to `10`. Its own floor would have been `3`.

This file does not transfer a token.
