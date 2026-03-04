import { create } from "zustand";

export interface LOBSnapshot {
  symbol: string;
  best_bid: number;
  best_ask: number;
}

interface LOBState {
  snapshot: LOBSnapshot | null;
  setSnapshot: (s: LOBSnapshot) => void;
}

export const useLOBStore = create<LOBState>((set) => ({
  snapshot: null,
  setSnapshot: (snapshot) => set({ snapshot })
}));

