import { useState } from "react";
import { useLOB } from "./hooks/useLOB";
import { useLOBStore } from "./store/useLOBStore";
import { TopOfBook } from "./components/TopOfBook";
import { DepthChart } from "./components/DepthChart";

export default function App() {
  const [symbol, setSymbol] = useState("AAPL");
  useLOB(symbol);
  const snapshot = useLOBStore((s) => s.snapshot);

  return (
    <div className="app-root">
      <header className="app-header">
        <div className="app-header-title">ITCH LOB Dashboard</div>
        <div className="app-symbol-input">
          <span style={{ fontSize: "0.8rem", color: "#9ca3af" }}>Symbol</span>
          <input
            value={symbol}
            onChange={(e) => setSymbol(e.target.value.toUpperCase())}
            maxLength={8}
          />
        </div>
      </header>
      <main className="app-main">
        <TopOfBook snapshot={snapshot} />
        <div className="panel">
          <div className="panel-title">Depth</div>
          <DepthChart bids={snapshot?.bids ?? []} asks={snapshot?.asks ?? []} />
        </div>
      </main>
    </div>
  );
}

