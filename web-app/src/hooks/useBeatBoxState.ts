import { useState, useEffect } from 'react';

interface Pattern {
  id: string;
  name: string;
  steps: boolean[];
  group: number;
}

interface SequencerState {
  steps: boolean[];
  tempo: number;
  currentPattern: string | null;
}

interface UseBeatBoxStateReturn {
  currentGroup: number;
  setCurrentGroup: (group: number) => void;
  activePads: Set<number>;
  setActivePads: React.Dispatch<React.SetStateAction<Set<number>>>;
  sequencerState: SequencerState;
  setSequencerState: React.Dispatch<React.SetStateAction<SequencerState>>;
  patterns: Pattern[];
  savePattern: (name: string) => void;
  loadPattern: (patternId: string) => void;
}

export const useBeatBoxState = (): UseBeatBoxStateReturn => {
  const [currentGroup, setCurrentGroup] = useState(0);
  const [activePads, setActivePads] = useState<Set<number>>(new Set());
  const [patterns, setPatterns] = useState<Pattern[]>([]);
  const [sequencerState, setSequencerState] = useState<SequencerState>({
    steps: Array(16).fill(false),
    tempo: 120,
    currentPattern: null
  });

  // Load patterns from localStorage on mount
  useEffect(() => {
    const savedPatterns = localStorage.getItem('beatbox-patterns');
    if (savedPatterns) {
      try {
        setPatterns(JSON.parse(savedPatterns));
      } catch (error) {
        console.error('Failed to load patterns:', error);
      }
    }
  }, []);

  // Save patterns to localStorage when they change
  useEffect(() => {
    localStorage.setItem('beatbox-patterns', JSON.stringify(patterns));
  }, [patterns]);

  const savePattern = (name: string): void => {
    const newPattern: Pattern = {
      id: Date.now().toString(),
      name,
      steps: [...sequencerState.steps],
      group: currentGroup
    };
    
    setPatterns(prev => [...prev, newPattern]);
    setSequencerState(prev => ({ ...prev, currentPattern: newPattern.id }));
  };

  const loadPattern = (patternId: string): void => {
    const pattern = patterns.find(p => p.id === patternId);
    if (pattern) {
      setSequencerState(prev => ({
        ...prev,
        steps: [...pattern.steps],
        currentPattern: patternId
      }));
      setCurrentGroup(pattern.group);
    }
  };

  return {
    currentGroup,
    setCurrentGroup,
    activePads,
    setActivePads,
    sequencerState,
    setSequencerState,
    patterns,
    savePattern,
    loadPattern
  };
};