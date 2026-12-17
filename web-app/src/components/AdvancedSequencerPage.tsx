import { useState, useEffect } from 'react';

interface PatternChain {
  id: string;
  name: string;
  patterns: string[]; // Array of pattern names in order
  loopStart: number;
  loopEnd: number;
  createdAt: string;
}

interface AdvancedSequencerPageProps {
  currentGroup: number;
  isPlaying: boolean;
  setIsPlaying: (playing: boolean) => void;
  trackSpeed: number;
  setTrackSpeed: (speed: number) => void;
}

export function AdvancedSequencerPage({ 
  currentGroup, 
  isPlaying, 
  setIsPlaying, 
  trackSpeed, 
  setTrackSpeed 
}: AdvancedSequencerPageProps) {
  const [steps, setSteps] = useState<boolean[]>(Array(16).fill(false));
  const [currentStep, setCurrentStep] = useState(0);
  const [patterns, setPatterns] = useState<Record<string, boolean[]>>({});
  const [patternName, setPatternName] = useState('');
  const [chains, setChains] = useState<PatternChain[]>([]);
  const [activeChain, setActiveChain] = useState<PatternChain | null>(null);
  const [chainPosition, setChainPosition] = useState(0);
  const [showChainEditor, setShowChainEditor] = useState(false);

  // Load chains from localStorage
  useEffect(() => {
    const saved = localStorage.getItem('br-beatbox-chains');
    if (saved) {
      setChains(JSON.parse(saved));
    }
  }, []);

  // Simple sequencer playback simulation
  useEffect(() => {
    if (!isPlaying) return;

    const interval = setInterval(() => {
      setCurrentStep((prev) => {
        const nextStep = (prev + 1) % 16;
        
        // If we're playing a chain and reached the end, move to next pattern
        if (activeChain && nextStep === 0) {
          setChainPosition(prevPos => {
            let nextPos = prevPos + 1;
            
            // Handle looping
            if (nextPos > activeChain.loopEnd) {
              nextPos = activeChain.loopStart;
            }
            
            // Load the next pattern in the chain
            const patternName = activeChain.patterns[nextPos];
            if (patternName && patterns[patternName]) {
              setSteps([...patterns[patternName]]);
            }
            
            return nextPos;
          });
        }
        
        return nextStep;
      });
    }, (60 / trackSpeed) * 1000 / 4); // 16th notes

    return () => clearInterval(interval);
  }, [isPlaying, trackSpeed, activeChain, patterns]);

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

  const saveChain = (name: string, patternNames: string[]) => {
    const chain: PatternChain = {
      id: Date.now().toString(),
      name,
      patterns: patternNames,
      loopStart: 0,
      loopEnd: patternNames.length - 1,
      createdAt: new Date().toISOString(),
    };

    const updatedChains = [...chains, chain];
    setChains(updatedChains);
    localStorage.setItem('br-beatbox-chains', JSON.stringify(updatedChains));
    setShowChainEditor(false);
  };

  const loadChain = (chain: PatternChain) => {
    setActiveChain(chain);
    setChainPosition(0);
    
    // Load the first pattern in the chain
    if (chain.patterns.length > 0) {
      const firstPattern = chain.patterns[0];
      if (patterns[firstPattern]) {
        setSteps([...patterns[firstPattern]]);
      }
    }
  };

  const deleteChain = (chainId: string) => {
    const updatedChains = chains.filter(c => c.id !== chainId);
    setChains(updatedChains);
    localStorage.setItem('br-beatbox-chains', JSON.stringify(updatedChains));
    
    if (activeChain?.id === chainId) {
      setActiveChain(null);
    }
  };

  return (
    <div className="advanced-sequencer-page">
      <div className="sequencer-header">
        <h2>Advanced Sequencer - Group {currentGroup + 1}</h2>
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
              setChainPosition(0);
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

      {activeChain && (
        <div className="chain-indicator">
          <span>Playing Chain: {activeChain.name}</span>
          <span>Position: {chainPosition + 1} / {activeChain.patterns.length}</span>
          <button 
            className="stop-chain-btn"
            onClick={() => setActiveChain(null)}
          >
            Stop Chain
          </button>
        </div>
      )}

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
        <button 
          className="chain-editor-btn"
          onClick={() => setShowChainEditor(true)}
        >
          🔗 Create Chain
        </button>
      </div>

      <div className="patterns-and-chains">
        <div className="pattern-list">
          <h3>Patterns</h3>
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

        <div className="chain-list">
          <h3>Chains</h3>
          {chains.length === 0 ? (
            <p>No chains created yet</p>
          ) : (
            <div className="chain-grid">
              {chains.map(chain => (
                <div key={chain.id} className="chain-item">
                  <button
                    className={`chain-btn ${activeChain?.id === chain.id ? 'active' : ''}`}
                    onClick={() => loadChain(chain)}
                  >
                    {chain.name}
                  </button>
                  <button 
                    className="delete-chain-btn"
                    onClick={() => deleteChain(chain.id)}
                  >
                    🗑️
                  </button>
                </div>
              ))}
            </div>
          )}
        </div>
      </div>

      {showChainEditor && (
        <ChainEditor
          patterns={Object.keys(patterns)}
          onSave={saveChain}
          onClose={() => setShowChainEditor(false)}
        />
      )}
    </div>
  );
}

interface ChainEditorProps {
  patterns: string[];
  onSave: (name: string, patternNames: string[]) => void;
  onClose: () => void;
}

function ChainEditor({ patterns, onSave, onClose }: ChainEditorProps) {
  const [chainName, setChainName] = useState('');
  const [selectedPatterns, setSelectedPatterns] = useState<string[]>([]);

  const togglePattern = (patternName: string) => {
    setSelectedPatterns(prev => 
      prev.includes(patternName)
        ? prev.filter(p => p !== patternName)
        : [...prev, patternName]
    );
  };

  const movePattern = (index: number, direction: 'up' | 'down') => {
    setSelectedPatterns(prev => {
      const next = [...prev];
      const newIndex = direction === 'up' ? index - 1 : index + 1;
      
      if (newIndex < 0 || newIndex >= next.length) return prev;
      
      [next[index], next[newIndex]] = [next[newIndex], next[index]];
      return next;
    });
  };

  const handleSave = () => {
    if (chainName.trim() && selectedPatterns.length > 0) {
      onSave(chainName.trim(), selectedPatterns);
    }
  };

  return (
    <div className="chain-editor">
      <div className="chain-editor-content">
        <div className="chain-editor-header">
          <h3>Create Pattern Chain</h3>
          <button className="close-btn" onClick={onClose}>✕</button>
        </div>

        <div className="chain-name-input">
          <input
            type="text"
            placeholder="Chain name"
            value={chainName}
            onChange={(e) => setChainName(e.target.value)}
          />
        </div>

        <div className="available-patterns">
          <h4>Available Patterns</h4>
          <div className="pattern-buttons">
            {patterns.map(pattern => (
              <button
                key={pattern}
                className={`pattern-select-btn ${selectedPatterns.includes(pattern) ? 'selected' : ''}`}
                onClick={() => togglePattern(pattern)}
              >
                {pattern}
              </button>
            ))}
          </div>
        </div>

        <div className="chain-order">
          <h4>Chain Order</h4>
          {selectedPatterns.length === 0 ? (
            <p>Select patterns above to build your chain</p>
          ) : (
            <div className="chain-sequence">
              {selectedPatterns.map((pattern, index) => (
                <div key={index} className="chain-sequence-item">
                  <span className="sequence-number">{index + 1}</span>
                  <span className="sequence-pattern">{pattern}</span>
                  <div className="sequence-controls">
                    <button 
                      onClick={() => movePattern(index, 'up')}
                      disabled={index === 0}
                    >
                      ↑
                    </button>
                    <button 
                      onClick={() => movePattern(index, 'down')}
                      disabled={index === selectedPatterns.length - 1}
                    >
                      ↓
                    </button>
                    <button 
                      onClick={() => togglePattern(pattern)}
                    >
                      ✕
                    </button>
                  </div>
                </div>
              ))}
            </div>
          )}
        </div>

        <div className="chain-editor-actions">
          <button 
            className="save-chain-btn"
            onClick={handleSave}
            disabled={!chainName.trim() || selectedPatterns.length === 0}
          >
            💾 Save Chain
          </button>
          <button className="cancel-btn" onClick={onClose}>
            Cancel
          </button>
        </div>
      </div>
    </div>
  );
}