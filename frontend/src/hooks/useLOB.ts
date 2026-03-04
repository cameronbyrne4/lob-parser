import { useEffect } from "react";
import { useLOBStore } from "../store/useLOBStore";

const apiUrl = import.meta.env.VITE_API_URL ?? "ws://localhost:8000";

export function useLOB(symbol: string) {
  const setSnapshot = useLOBStore((s) => s.setSnapshot);

  useEffect(() => {
    if (!symbol) return;

    const url = `${apiUrl}/ws/lob/${encodeURIComponent(symbol.toUpperCase())}`;
    const ws = new WebSocket(url);

    ws.onmessage = (event) => {
      try {
        const data = JSON.parse(event.data);
        if (data && typeof data === "object") {
          setSnapshot({
            symbol: data.symbol ?? symbol.toUpperCase(),
            best_bid: data.best_bid ?? 0,
            best_ask: data.best_ask ?? 0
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
  }, [symbol, setSnapshot]);
}

