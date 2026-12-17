import React, { useState } from 'react';

interface SequencerProps {
  sequencerState: {
    steps: boolean[];
    tempo: number;
    currentPattern: string | null;
  };
  currentStep: number;
  isPlaying: boolean;
  onStepClick: (step: number) => void;
  onPlayPause: () => void;
  onSavePattern: (name: string) => void;
}

const Sequencer: React.FC<SequencerProps> = ({
  sequencerState,
  currentStep,
  isPlaying,
  onStepClick,
  onPlayPause,
  onSavePattern
}) => {
  const [patternName, setPatternName] = useState('');

  const handleSave = () => {
    if (patternName.trim()) {
      onSavePattern(patternName.trim());
      setPatternName('');
    }
  };

  return (
    <div>
      <div className="sequencer-header">
        <h3 style={{ color: '#ff6b35', margin: 0 }}>16-Step Sequencer</h3>
        <div className="transport-controls">
          <button
            className={`play-button ${isPlaying ? 'playing' : ''}`}
            onClick={onPlayPause}
          >
            {isPlaying ? '⏸' : '▶'}
          </button>
          <div className="tempo-control">
            <span style={{ color: '#ccc', fontSize: '0.9rem' }}>Tempo:</span>
            <input
              type="range"
              min="60"
              max="200"
              value={sequencerState.tempo}
              onChange={(e) => {
                // This would update the tempo in the parent component
                console.log('Tempo change:', e.target.value);
              }}
              className="tempo-slider"
            />
            <span style={{ color: '#ff6b35', fontWeight: 'bold', minWidth: '40px' }}>
              {sequencerState.tempo} BPM
            </span>
          </div>
        </div>
      </div>
      
      <div className="sequencer-grid">
        {sequencerState.steps.map((isActive, index) => (
          <div
            key={index}
            className={`seq-step ${isActive ? 'active' : ''} ${index === currentStep && isPlaying ? 'current' : ''}`}
            onClick={() => onStepClick(index)}
          />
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
          className="button"
          onClick={handleSave}
          disabled={!patternName.trim()}
        >
          💾 Save Pattern
        </button>
      </div>
    </div>
  );
};

export default Sequencer;