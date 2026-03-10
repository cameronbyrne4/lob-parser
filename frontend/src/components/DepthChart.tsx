import { useEffect, useMemo, useRef, useState } from "react";
import type { LOBLevel } from "../store/useLOBStore";
import { useLOBStore } from "../store/useLOBStore";

interface Props {
  bids: LOBLevel[];
  asks: LOBLevel[];
  bestBid: number;
  bestAsk: number;
}

type Side = "bid" | "ask";
type Pt = { price: number; levelQty: number; cumQty: number; side: Side };

function clamp(n: number, lo: number, hi: number) {
  return Math.max(lo, Math.min(hi, n));
}

function binLevels(levels: LOBLevel[], side: Side, bin: number) {
  const m = new Map<number, number>();
  const clean = levels.filter((l) => l.side === side && l.price > 0 && l.qty > 0);
  for (const l of clean) {
    const key = side === "bid" ? Math.floor(l.price / bin) * bin : Math.ceil(l.price / bin) * bin;
    m.set(key, (m.get(key) ?? 0) + l.qty);
  }
  const out = Array.from(m.entries()).map(([price, qty]) => ({ price, qty, side }));
  out.sort((a, b) => (side === "bid" ? b.price - a.price : a.price - b.price));
  return out;
}

function wallPrices(levels: { price: number; qty: number }[]) {
  if (levels.length < 5) return new Set<number>();
  const qtys = levels.map((l) => l.qty).sort((a, b) => a - b);
  const mid = qtys[Math.floor(qtys.length / 2)] ?? 0;
  const threshold = Math.max(mid * 3, 500);
  const s = new Set<number>();
  for (const l of levels) {
    if (l.qty >= threshold) s.add(l.price);
  }
  return s;
}

export function DepthChart({ bids, asks, bestBid, bestAsk }: Props) {
  const scaleMode = useLOBStore((s) => s.scaleMode);
  const binSize = useLOBStore((s) => s.binSize);
  const setScaleMode = useLOBStore((s) => s.setScaleMode);
  const setBinSize = useLOBStore((s) => s.setBinSize);

  const canvasRef = useRef<HTMLCanvasElement | null>(null);
  const wrapRef = useRef<HTMLDivElement | null>(null);
  const [hover, setHover] = useState<Pt | null>(null);

  const model = useMemo(() => {
    const bin = Math.max(0.0001, binSize);
    const binnedBids = binLevels(bids, "bid", bin);
    const binnedAsks = binLevels(asks, "ask", bin);

    const mid = bestBid > 0 && bestAsk > 0 ? (bestBid + bestAsk) / 2 : 0;
    const sprPct = mid > 0 ? ((bestAsk - bestBid) / mid) * 100 : 0;

    const prices = [...binnedBids.map((b) => b.price), ...binnedAsks.map((a) => a.price)];
    const rawMin = prices.length ? Math.min(...prices) : 0;
    const rawMax = prices.length ? Math.max(...prices) : 1;
    // Anchor the visible domain around mid so both sides "meet" at center.
    const spanLeft = mid ? Math.max(0, mid - rawMin) : Math.max(0, rawMax - rawMin);
    const spanRight = mid ? Math.max(0, rawMax - mid) : Math.max(0, rawMax - rawMin);
    const span = Math.max(spanLeft, spanRight) || 1;
    const xMin = mid ? mid - span : rawMin;
    const xMax = mid ? mid + span : rawMax;

    const pts: Pt[] = [];
    let cum = 0;
    for (const l of binnedBids) {
      cum += l.qty;
      pts.push({ price: l.price, levelQty: l.qty, cumQty: cum, side: "bid" });
    }
    cum = 0;
    for (const l of binnedAsks) {
      cum += l.qty;
      pts.push({ price: l.price, levelQty: l.qty, cumQty: cum, side: "ask" });
    }
    const yMax = pts.length ? Math.max(...pts.map((p) => p.cumQty)) * 1.1 : 1;

    return {
      xMin,
      xMax,
      yMax: yMax || 1,
      mid,
      sprPct,
      pts,
      bidWalls: wallPrices(binnedBids),
      askWalls: wallPrices(binnedAsks)
    };
  }, [bids, asks, binSize, bestBid, bestAsk]);

  const pickNearest = (price: number) => {
    let best: Pt | null = null;
    let bestD = Infinity;
    for (const p of model.pts) {
      const d = Math.abs(p.price - price);
      if (d < bestD) {
        bestD = d;
        best = p;
      }
    }
    return best;
  };

  useEffect(() => {
    const canvas = canvasRef.current;
    const wrap = wrapRef.current;
    if (!canvas || !wrap) return;

    const dpr = window.devicePixelRatio || 1;
    const rect = wrap.getBoundingClientRect();
    const width = Math.max(560, Math.floor(rect.width));
    const height = 420;

    canvas.width = Math.floor(width * dpr);
    canvas.height = Math.floor(height * dpr);
    canvas.style.width = `${width}px`;
    canvas.style.height = `${height}px`;

    const ctx = canvas.getContext("2d");
    if (!ctx) return;
    ctx.setTransform(dpr, 0, 0, dpr, 0, 0);

    const { xMin, xMax, yMax, mid, sprPct, pts, bidWalls, askWalls } = model;

    // Frame
    ctx.clearRect(0, 0, width, height);
    ctx.fillStyle = "#071224";
    ctx.fillRect(0, 0, width, height);
    ctx.strokeStyle = "#2b3a50";
    ctx.lineWidth = 1;
    ctx.strokeRect(0.5, 0.5, width - 1, height - 1);

    const margin = { l: 54, r: 18, t: 18, b: 34 };
    const iw = width - margin.l - margin.r;
    const ih = height - margin.t - margin.b;

    const x = (p: number) => {
      if (xMax === xMin) return margin.l + iw / 2;
      return margin.l + ((p - xMin) / (xMax - xMin)) * iw;
    };

    const y = (v: number) => {
      const vv = clamp(v, 0, yMax);
      if (scaleMode === "log") {
        const a = Math.log10(1);
        const b = Math.log10(yMax + 1);
        const t = (Math.log10(vv + 1) - a) / (b - a || 1);
        return margin.t + (1 - t) * ih;
      }
      return margin.t + (1 - vv / (yMax || 1)) * ih;
    };

    // Grid
    ctx.strokeStyle = "rgba(147,197,253,0.12)";
    ctx.beginPath();
    for (let i = 0; i <= 8; i++) {
      const xx = margin.l + (iw * i) / 8;
      ctx.moveTo(xx, margin.t);
      ctx.lineTo(xx, margin.t + ih);
    }
    for (let i = 0; i <= 6; i++) {
      const yy = margin.t + (ih * i) / 6;
      ctx.moveTo(margin.l, yy);
      ctx.lineTo(margin.l + iw, yy);
    }
    ctx.stroke();

    // Axes labels
    ctx.fillStyle = "#a7b4c7";
    ctx.font = '11px "Lucida Console", Monaco, monospace';
    ctx.textBaseline = "middle";
    ctx.textAlign = "right";
    for (let i = 0; i <= 4; i++) {
      const v = (yMax * i) / 4;
      ctx.fillText(`${Math.round(v)}`, margin.l - 8, y(v));
    }
    ctx.textAlign = "center";
    ctx.textBaseline = "top";
    for (let i = 0; i <= 6; i++) {
      const p = xMin + ((xMax - xMin) * i) / 6;
      ctx.fillText(p.toFixed(2), x(p), margin.t + ih + 8);
    }

    // Mid / spread
    if (mid) {
      const xx = x(mid);
      ctx.strokeStyle = "rgba(219,234,254,0.45)";
      ctx.setLineDash([4, 4]);
      ctx.beginPath();
      ctx.moveTo(xx, margin.t);
      ctx.lineTo(xx, margin.t + ih);
      ctx.stroke();
      ctx.setLineDash([]);

      ctx.fillStyle = "#dbeafe";
      ctx.textAlign = "left";
      ctx.textBaseline = "alphabetic";
      ctx.fillText(`MID ${mid.toFixed(4)}  SPR ${sprPct.toFixed(2)}%`, margin.l + 8, 14);
    }

    const drawSide = (side: Side) => {
      const sidePts = pts
        .filter((p) => p.side === side)
        .sort((a, b) => (side === "bid" ? b.price - a.price : a.price - b.price));
      if (!sidePts.length) return;

      ctx.beginPath();
      let started = false;
      for (const p of sidePts) {
        const xx = x(p.price);
        const yy = y(p.cumQty);
        if (!started) {
          // Start at mid (center) so bids/asks "meet" with only the spread as gap.
          const anchor = mid || p.price;
          ctx.moveTo(x(anchor), y(0));
          started = true;
        }
        ctx.lineTo(xx, y(0));
        ctx.lineTo(xx, yy);
      }
      const last = sidePts[sidePts.length - 1]!;
      ctx.lineTo(x(last.price), y(0));
      if (mid) {
        ctx.lineTo(x(mid), y(0));
      }
      ctx.closePath();

      if (side === "bid") {
        ctx.fillStyle = "rgba(57,211,83,0.18)";
        ctx.strokeStyle = "rgba(57,211,83,0.9)";
      } else {
        ctx.fillStyle = "rgba(255,107,107,0.16)";
        ctx.strokeStyle = "rgba(255,107,107,0.9)";
      }
      ctx.fill();
      ctx.lineWidth = 1.2;
      ctx.stroke();

      const walls = side === "bid" ? bidWalls : askWalls;
      ctx.strokeStyle = side === "bid" ? "rgba(57,211,83,0.55)" : "rgba(255,107,107,0.55)";
      for (const p of sidePts) {
        if (!walls.has(p.price)) continue;
        const xx = x(p.price);
        ctx.beginPath();
        ctx.moveTo(xx, margin.t);
        ctx.lineTo(xx, margin.t + ih);
        ctx.stroke();
      }
    };

    drawSide("bid");
    drawSide("ask");

    // Hover crosshair + tooltip
    if (hover) {
      const xx = x(hover.price);
      const yy = y(hover.cumQty);
      ctx.strokeStyle = "rgba(219,234,254,0.35)";
      ctx.setLineDash([3, 3]);
      ctx.beginPath();
      ctx.moveTo(xx, margin.t);
      ctx.lineTo(xx, margin.t + ih);
      ctx.moveTo(margin.l, yy);
      ctx.lineTo(margin.l + iw, yy);
      ctx.stroke();
      ctx.setLineDash([]);

      ctx.fillStyle = "rgba(7,18,36,0.92)";
      ctx.strokeStyle = "#2b3a50";
      ctx.lineWidth = 1;
      const boxW = 250;
      const boxH = 54;
      const bx = clamp(xx + 10, margin.l, margin.l + iw - boxW);
      const by = clamp(yy - 10 - boxH, margin.t, margin.t + ih - boxH);
      ctx.fillRect(bx, by, boxW, boxH);
      ctx.strokeRect(bx + 0.5, by + 0.5, boxW - 1, boxH - 1);

      ctx.fillStyle = "#e2e8f0";
      ctx.font = '11px "Lucida Console", Monaco, monospace';
      ctx.textAlign = "left";
      ctx.textBaseline = "top";
      ctx.fillText(
        `${hover.side.toUpperCase()}  P=${hover.price.toFixed(4)}  Lvl=${Math.round(hover.levelQty)}  Cum=${Math.round(hover.cumQty)}`,
        bx + 8,
        by + 8
      );
      ctx.fillStyle = "#94a3b8";
      ctx.fillText(`Hover to inspect`, bx + 8, by + 30);
    }
  }, [model, scaleMode, hover]);

  return (
    <div>
      <div style={{ display: "flex", gap: 8, alignItems: "center", marginBottom: 8 }}>
        <span className="k">Scale</span>
        <select className="input" value={scaleMode} onChange={(e) => setScaleMode(e.target.value as any)}>
          <option value="linear">Linear</option>
          <option value="log">Log</option>
        </select>
        <span className="k">Binning</span>
        <select className="input" value={binSize} onChange={(e) => setBinSize(Number(e.target.value))}>
          <option value={0.01}>$0.01</option>
          <option value={0.05}>$0.05</option>
          <option value={0.1}>$0.10</option>
          <option value={0.25}>$0.25</option>
          <option value={0.5}>$0.50</option>
          <option value={1}>$1.00</option>
        </select>
        <span className="tag">
          <span className="dot" />
          Walls highlighted
        </span>
      </div>

      <div
        ref={wrapRef}
        style={{
          border: "1px solid #22324a",
          borderRadius: 2,
          background: "#071224",
          overflow: "hidden"
        }}
      >
        <canvas
          ref={canvasRef}
          onMouseLeave={() => setHover(null)}
          onMouseMove={(e) => {
            const wrap = wrapRef.current;
            if (!wrap) return;
            const rect = wrap.getBoundingClientRect();
            const xpx = e.clientX - rect.left;
            const marginL = 54;
            const marginR = 18;
            const iw = rect.width - marginL - marginR;
            const t = clamp((xpx - marginL) / (iw || 1), 0, 1);
            const price = model.xMin + t * (model.xMax - model.xMin);
            setHover(pickNearest(price));
          }}
        />
      </div>
    </div>
  );
}

