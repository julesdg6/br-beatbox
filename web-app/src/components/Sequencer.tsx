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
      <div className="sequencer">
        {sequencerState.steps.map((isActive, index) => (
          <div
            key={index}
            className={`seq-step ${isActive ? 'active' : ''} ${index === currentStep && isPlaying ? 'current' : ''}`}
            onClick={() => onStepClick(index)}
          />
        ))}
      </div>
      
      <div style={{ marginTop: '1rem', display: 'flex', gap: '0.5rem', alignItems: 'center' }}>
        <button
          className="button"
          onClick={onPlayPause}
        >
          {isPlaying ? '⏸ Pause' : '▶ Play'}
        </button>
        
        <input
          type="text"
          placeholder="Pattern name"
          value={patternName}
          onChange={(e) => setPatternName(e.target.value)}
          style={{
            padding: '0.5rem',
            border: '1px solid #555',
            borderRadius: '4px',
            background: '#333',
            color: 'white',
            flex: 1
          }}
        />
        
        <button
          className="button secondary"
          onClick={handleSave}
          disabled={!patternName.trim()}
        >
          💾 Save
        </button>
      </div>
      
      <div style={{ marginTop: '1rem' }}>
        <label style={{ display: 'block', marginBottom: '0.5rem', color: '#ccc' }}>
          Tempo: {sequencerState.tempo} BPM
        </label>
        <input
          type="range"
          min="60"
          max="200"
          value={sequencerState.tempo}
          onChange={(e) => {
            // This would update the tempo in the parent component
            console.log('Tempo change:', e.target.value);
          }}
          style={{ width: '100%' }}
        />
      </div>
    </div>
  );
};

export default Sequencer;