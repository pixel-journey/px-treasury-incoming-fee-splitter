import { describe, it } from "node:test";
import assert from "node:assert/strict";
import { allocate, assertConfig, isExactBps } from "./split.ts";

describe("a zero leg can look exact and still be refused", () => {
  it("treats 0 plus 10000 as exact, then refuses the config", () => {
    const legs = [{ bps: 0 }, { bps: 10000 }];
    assert.equal(isExactBps(legs), true);
    assert.throws(
      () =>
        assertConfig({
          symbol: "WAX",
          legs: [
            { to: "treasury.a", bps: 0 },
            { to: "treasury.b", bps: 10000 },
          ],
        }),
      /from 1 to 10000/,
    );
  });

  it("gives the last leg 4 of 10 when the floors only explain 3", () => {
    const rows = allocate(10n, {
      symbol: "WAX",
      legs: [
        { to: "treasury.a", bps: 3333 },
        { to: "treasury.b", bps: 3333 },
        { to: "treasury.c", bps: 3334 },
      ],
    });
    assert.deepEqual(rows, [
      { to: "treasury.a", amount: 3n },
      { to: "treasury.b", amount: 3n },
      { to: "treasury.c", amount: 4n },
    ]);
  });
});
