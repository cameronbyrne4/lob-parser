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

interface LOBState {
  snapshot: LOBSnapshot | null;
  setSnapshot: (s: LOBSnapshot) => void;
}

export const useLOBStore = create<LOBState>((set) => ({
  snapshot: null,
  setSnapshot: (snapshot) => set({ snapshot })
}));


