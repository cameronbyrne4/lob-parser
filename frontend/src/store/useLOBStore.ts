import { create } from "zustand";

export interface LOBLevel {
  price: number;
  qty: number;
  side: "bid" | "ask";
}

export interface LOBSnapshot {
  symbol: string;
  best_bid: number;
  best_ask: number;
  bids: LOBLevel[];
  asks: LOBLevel[];
}

export type ScaleMode = "linear" | "log";

interface LOBState {
  snapshot: LOBSnapshot | null;
  setSnapshot: (s: LOBSnapshot) => void;

  connected: boolean;
  setConnected: (v: boolean) => void;

  scaleMode: ScaleMode;
  setScaleMode: (v: ScaleMode) => void;

  binSize: number; // dollars (e.g., 0.01, 0.1, 1)
  setBinSize: (v: number) => void;
}

export const useLOBStore = create<LOBState>((set) => ({
  snapshot: null,
  setSnapshot: (snapshot) => set({ snapshot }),

  connected: false,
  setConnected: (connected) => set({ connected }),

  scaleMode: "linear",
  setScaleMode: (scaleMode) => set({ scaleMode }),

  binSize: 0.01,
  setBinSize: (binSize) => set({ binSize })
}));


