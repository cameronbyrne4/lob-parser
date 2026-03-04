import { LOBSnapshot } from "../store/useLOBStore";

interface Props {
  snapshot: LOBSnapshot | null;
}

export function TopOfBook({ snapshot }: Props) {
  const bid = snapshot?.best_bid ?? 0;
  const ask = snapshot?.best_ask ?? 0;
  const symbol = snapshot?.symbol ?? "—";

  return (
    <div className="panel">
      <div className="panel-title">Top of Book</div>
      <div style={{ display: "flex", justifyContent: "space-between", alignItems: "center" }}>
        <div style={{ fontSize: "1rem", color: "#9ca3af" }}>{symbol}</div>
        <span className="status-pill">Live</span>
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

