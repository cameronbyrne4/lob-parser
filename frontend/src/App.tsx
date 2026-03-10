import { useMemo, useState } from "react";
import { useLOB } from "./hooks/useLOB";
import { useLOBStore } from "./store/useLOBStore";
import { TopOfBook } from "./components/TopOfBook";
import { DepthChart } from "./components/DepthChart";

export default function App() {
  const [symbol, setSymbol] = useState("AAPL");
  useLOB(symbol);
  const snapshot = useLOBStore((s) => s.snapshot);
  const connected = useLOBStore((s) => s.connected);

  const headerTime = useMemo(() => {
    const d = new Date();
    const t = `${String(d.getHours()).padStart(2, "0")}:${String(d.getMinutes()).padStart(2, "0")}:${String(
      d.getSeconds()
    ).padStart(2, "0")}`;
    return t;
  }, [snapshot?.best_bid, snapshot?.best_ask]);

  return (
    <div className="app-root">
      <header className="app-header">
        <div className="app-header-title">NASDAQ ITCH — LOB TERMINAL</div>
        <div style={{ display: "flex", gap: 10, alignItems: "center" }}>
          <span className={`tag ${connected ? "live" : "dead"}`}>
            <span className="dot" />
            {connected ? "CONNECTED" : "DISCONNECTED"}
          </span>
          <span className="tag mono">
            <span className="dot" />
            {headerTime}
          </span>
          <div className="app-symbol-input" style={{ gap: 6 }}>
            <span style={{ fontSize: 11, color: "#93c5fd", textTransform: "uppercase", letterSpacing: "0.06em" }}>
              Symbol
            </span>
            <input value={symbol} onChange={(e) => setSymbol(e.target.value.toUpperCase())} maxLength={8} />
          </div>
        </div>
      </header>
      <main className="app-main">
        <div className="page-wrap">
          <div className="two-col">
            <div className="two-col-left">
              <TopOfBook snapshot={snapshot} />
            </div>
            <div className="two-col-right panel">
              <div className="panel-title">Depth Chart</div>
              <DepthChart
                bids={snapshot?.bids ?? []}
                asks={snapshot?.asks ?? []}
                bestBid={snapshot?.best_bid ?? 0}
                bestAsk={snapshot?.best_ask ?? 0}
              />
            </div>
          </div>
        </div>
      </main>
    </div>
  );
}

