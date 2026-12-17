import { useState, useEffect } from 'react';

interface SequencerPageProps {
  currentGroup: number;
  isPlaying: boolean;
  setIsPlaying: (playing: boolean) => void;
  trackSpeed: number;
  setTrackSpeed: (speed: number) => void;
}

export function SequencerPage({ 
  currentGroup, 
  isPlaying, 
  setIsPlaying, 
  trackSpeed, 
  setTrackSpeed 
}: SequencerPageProps) {
  const [steps, setSteps] = useState<boolean[]>(Array(16).fill(false));
  const [currentStep, setCurrentStep] = useState(0);
  const [patterns, setPatterns] = useState<Record<string, boolean[]>>({});
  const [patternName, setPatternName] = useState('');

  // Simple sequencer playback simulation
  useEffect(() => {
    if (!isPlaying) return;

    const interval = setInterval(() => {
      setCurrentStep((prev) => (prev + 1) % 16);
    }, (60 / trackSpeed) * 1000 / 4); // 16th notes

    return () => clearInterval(interval);
  }, [isPlaying, trackSpeed]);

  const toggleStep = (index: number) => {
    setSteps(prev => {
      const next = [...prev];
      next[index] = !next[index];
      return next;
    });
  };

  const savePattern = () => {
    if (patternName.trim()) {
      setPatterns(prev => ({
        ...prev,
        [patternName.trim()]: [...steps]
      }));
      setPatternName('');
    }
  };

  const loadPattern = (name: string) => {
    if (patterns[name]) {
      setSteps([...patterns[name]]);
    }
  };

  return (
    <div className="sequencer-page">
      <div className="sequencer-header">
        <h2>Sequencer - Group {currentGroup + 1}</h2>
        <div className="transport-controls">
          <button 
            className={`transport-btn ${isPlaying ? 'playing' : ''}`}
            onClick={() => setIsPlaying(!isPlaying)}
          >
            {isPlaying ? '⏸' : '▶'}
          </button>
          <button 
            className="transport-btn"
            onClick={() => {
              setIsPlaying(false);
              setCurrentStep(0);
            }}
          >
            ⏹
          </button>
          <div className="tempo-control">
            <span>Tempo: {trackSpeed} BPM</span>
            <input
              type="range"
              min="60"
              max="200"
              value={trackSpeed}
              onChange={(e) => setTrackSpeed(Number(e.target.value))}
              className="tempo-slider"
            />
          </div>
        </div>
      </div>

      <div className="sequencer-grid">
        {steps.map((isActive, index) => (
          <div
            key={index}
            className={`seq-step ${isActive ? 'active' : ''} ${index === currentStep && isPlaying ? 'current' : ''}`}
            onClick={() => toggleStep(index)}
          >
            <span className="step-number">{index + 1}</span>
          </div>
        ))}
      </div>

      <div className="pattern-controls">
        <input
          type="text"
          placeholder="Pattern name"
          value={patternName}
          onChange={(e) => setPatternName(e.target.value)}
          className="pattern-input"
        />
        <button 
          className="save-btn"
          onClick={savePattern}
          disabled={!patternName.trim()}
        >
          💾 Save Pattern
        </button>
      </div>

      <div className="pattern-list">
        <h3>Saved Patterns</h3>
        {Object.keys(patterns).length === 0 ? (
          <p>No patterns saved yet</p>
        ) : (
          <div className="pattern-grid">
            {Object.keys(patterns).map(name => (
              <button
                key={name}
                className="pattern-btn"
                onClick={() => loadPattern(name)}
              >
                {name}
              </button>
            ))}
          </div>
        )}
      </div>
    </div>
  );
}