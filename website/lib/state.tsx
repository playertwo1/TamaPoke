"use client";

// Site-wide state: the friend hatched at the top of the page and
// the candy bought in the chess section (fed to the friend in the care demo).
import { createContext, useCallback, useContext, useMemo, useState, type ReactNode } from "react";
import { dict, type Key, type Lang, type StarterId } from "./dict";

type State = {
  lang: Lang;
  starter: StarterId;
  hatched: boolean;
  hatch: (s: StarterId) => void;
  candy: number;
  setCandy: (n: number | ((c: number) => number)) => void;
};

const Ctx = createContext<State | null>(null);

export function SiteProvider({ children }: { children: ReactNode }) {
  const lang: Lang = "en"; // the site is English only
  const [starter, setStarter] = useState<StarterId>("bulbasaur");
  const [hatched, setHatched] = useState(false);
  const [candy, setCandy] = useState(0);

  const hatch = useCallback((s: StarterId) => {
    setStarter(s);
    setHatched(true);
  }, []);

  const value = useMemo(
    () => ({ lang, starter, hatched, hatch, candy, setCandy }),
    [lang, starter, hatched, hatch, candy],
  );
  return <Ctx.Provider value={value}>{children}</Ctx.Provider>;
}

export function useSite() {
  const s = useContext(Ctx);
  if (!s) throw new Error("useSite outside SiteProvider");
  return s;
}

export function useT() {
  const { lang } = useSite();
  return useCallback(
    (k: Key, vars?: Record<string, string | number>) => {
      let s = dict[lang][k] ?? dict.en[k];
      if (vars) for (const [n, v] of Object.entries(vars)) s = s.replace(`{${n}}`, String(v));
      return s;
    },
    [lang],
  );
}
