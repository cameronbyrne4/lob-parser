import { LOBSnapshot, useLOBStore } from "../store/useLOBStore";

interface Props {
  snapshot: LOBSnapshot | null;
}

export function TopOfBook({ snapshot }: Props) {
  const connected = useLOBStore((s) => s.connected);
  const bid = snapshot?.best_bid ?? 0;
  const ask = snapshot?.best_ask ?? 0;
  const symbol = snapshot?.symbol ?? "—";
  const mid = bid > 0 && ask > 0 ? (bid + ask) / 2 : 0;
  const spr = bid > 0 && ask > 0 ? ask - bid : 0;
  const sprPct = mid > 0 ? (spr / mid) * 100 : 0;

  return (
    <div className="panel">
      <div className="panel-title">
        Quote
        <span className={`tag ${connected ? "live" : "dead"}`}>
          <span className="dot" />
          {connected ? "LIVE" : "OFFLINE"}
        </span>
      </div>
      <div style={{ display: "flex", justifyContent: "space-between", alignItems: "baseline" }}>
        <div className="mono" style={{ fontSize: 16, color: "#dbeafe" }}>
          {symbol}
        </div>
        <div className="mono" style={{ fontSize: 12, color: "#94a3b8" }}>
          MID {mid ? mid.toFixed(4) : "—"}{" "}
          {spr ? `SPR ${spr.toFixed(4)} (${sprPct.toFixed(2)}%)` : ""}
        </div>
      </div>
      <div className="top-of-book-grid">
        <div className="top-of-book-tile">
          <div className="top-of-book-label">Best Bid</div>
          <div className="top-of-book-value bid">
            {bid ? bid.toFixed(4) : "0.0000"}
          </div>
        </div>
        <div className="top-of-book-tile">
          <div className="top-of-book-label">Best Ask</div>
          <div className="top-of-book-value ask">
            {ask ? ask.toFixed(4) : "0.0000"}
          </div>
        </div>
      </div>
    </div>
  );
}

