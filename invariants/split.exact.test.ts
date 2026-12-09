import { describe, it } from "node:test";
import assert from "node:assert/strict";
import { bpsGap, isExactBps } from "./split.ts";

describe("isExactBps", () => {
  it("is true only when gap is zero", () => {
    const exact = [{ bps: 7000 }, { bps: 3000 }];
    assert.deepEqual(bpsGap(exact), { ok: true, sum: 10_000, gap: 0 });
    assert.equal(isExactBps(exact), true);
    const short = [{ bps: 7000 }, { bps: 2000 }];
    assert.equal(isExactBps(short), false);
  });
});
