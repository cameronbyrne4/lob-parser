import { useEffect, useRef } from "react";
import * as d3 from "d3";
import type { LOBLevel } from "../store/useLOBStore";

interface Props {
  bids: LOBLevel[];
  asks: LOBLevel[];
}

export function DepthChart({ bids, asks }: Props) {
  const svgRef = useRef<SVGSVGElement | null>(null);

  useEffect(() => {
    if (!svgRef.current) return;

    const svg = d3.select(svgRef.current);
    svg.selectAll("*").remove();

    const margin = { top: 10, right: 10, bottom: 20, left: 40 };
    const width = 800;
    const height = 360;
    const innerWidth = width - margin.left - margin.right;
    const innerHeight = height - margin.top - margin.bottom;

    const g = svg
      .attr("viewBox", `0 0 ${width} ${height}`)
      .append("g")
      .attr("transform", `translate(${margin.left},${margin.top})`);

    const clean = (levels: LOBLevel[], side: "bid" | "ask") =>
      levels
        .filter((l) => l.price > 0 && l.qty > 0 && l.side === side)
        .sort((a, b) => (side === "bid" ? b.price - a.price : a.price - b.price));

    const bidsClean = clean(bids, "bid");
    const asksClean = clean(asks, "ask");

    if (!bidsClean.length && !asksClean.length) {
      return;
    }

    const allPrices = [...bidsClean.map((b) => b.price), ...asksClean.map((a) => a.price)];
    const priceMin = d3.min(allPrices) ?? 0;
    const priceMax = d3.max(allPrices) ?? 0;

    const allQty = [
      ...bidsClean.reduce((acc: number[], l, i) => {
        const cum = (acc[i - 1] ?? 0) + l.qty;
        acc.push(cum);
        return acc;
      }, []),
      ...asksClean.reduce((acc: number[], l, i) => {
        const cum = (acc[i - 1] ?? 0) + l.qty;
        acc.push(cum);
        return acc;
      }, [])
    ];
    const qtyMax = (d3.max(allQty) ?? 0) * 1.1 || 1;

    const x = d3.scaleLinear().domain([priceMin, priceMax]).range([0, innerWidth]);
    const y = d3.scaleLinear().domain([0, qtyMax]).range([innerHeight, 0]);

    const makeDepthPath = (levels: LOBLevel[], side: "bid" | "ask") => {
      let cum = 0;
      const points: [number, number][] = [];
      for (const l of levels) {
        cum += l.qty;
        const px = x(l.price);
        const py = y(cum);
        if (!points.length) {
          points.push([px, y(0)]);
        }
        points.push([px, y(0)]);
        points.push([px, py]);
      }
      if (!points.length) return "";
      points.push([points[points.length - 1][0], y(0)]);
      const line = d3.line<[number, number]>().x((d) => d[0]).y((d) => d[1]);
      return line(points) ?? "";
    };

    const bidPath = makeDepthPath(bidsClean, "bid");
    const askPath = makeDepthPath(asksClean, "ask");

    g.append("g")
      .attr("transform", `translate(0,${innerHeight})`)
      .call(d3.axisBottom(x).ticks(6).tickFormat((d) => d.toFixed(2)));

    g.append("g")
      .call(d3.axisLeft(y).ticks(4))
      .selectAll("text")
      .style("font-size", "10px");

    if (bidPath) {
      g.append("path")
        .attr("d", bidPath)
        .attr("fill", "rgba(34,197,94,0.25)")
        .attr("stroke", "#22c55e")
        .attr("stroke-width", 1.5);
    }

    if (askPath) {
      g.append("path")
        .attr("d", askPath)
        .attr("fill", "rgba(249,115,22,0.25)")
        .attr("stroke", "#f97316")
        .attr("stroke-width", 1.5);
    }
  }, [bids, asks]);

  return <svg ref={svgRef} width={800} height={360} />;
}

