import { useEffect } from "react";
import { useLOBStore } from "../store/useLOBStore";

const apiUrl = import.meta.env.VITE_API_URL ?? "ws://localhost:8000";

export function useLOB(symbol: string) {
  const setSnapshot = useLOBStore((s) => s.setSnapshot);
  const setConnected = useLOBStore((s) => s.setConnected);

  useEffect(() => {
    if (!symbol) return;

    const url = `${apiUrl}/ws/lob/${encodeURIComponent(symbol.toUpperCase())}`;
    const ws = new WebSocket(url);

    setConnected(false);

    ws.onopen = () => setConnected(true);
    ws.onclose = () => setConnected(false);

    ws.onmessage = (event) => {
      try {
        const data = JSON.parse(event.data);
        if (data && typeof data === "object") {
          const bids = Array.isArray((data as any).bids)
            ? (data as any).bids.map((b: any) => ({
                price: Number(b.price) || 0,
                qty: Number(b.qty) || 0,
                side: "bid" as const
              }))
            : [];
          const asks = Array.isArray((data as any).asks)
            ? (data as any).asks.map((a: any) => ({
                price: Number(a.price) || 0,
                qty: Number(a.qty) || 0,
                side: "ask" as const
              }))
            : [];

          setSnapshot({
            symbol: (data.symbol as string) ?? symbol.toUpperCase(),
            best_bid: Number((data as any).best_bid) || 0,
            best_ask: Number((data as any).best_ask) || 0,
            bids,
            asks
          });
        }
      } catch {
        // ignore malformed messages
      }
    };

    ws.onerror = () => {
      // let the reconnect be manual for now
    };

    return () => {
      ws.close();
    };
  }, [symbol, setSnapshot, setConnected]);
}

