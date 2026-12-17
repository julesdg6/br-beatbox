import { useState, useCallback } from 'react';
import { useMidi } from './hooks/useMidi';
import { useBeatBoxState } from './hooks/useBeatBoxState';

// Pad definitions matching the app screenshot
const PAD_LABELS = [
  ['CHORD_1', 'CHORD_2', 'CHORD_3', 'CHORD_4'],
  ['PIANO_1', 'PIANO_2', 'KICK_1', 'BASS_1'],
  ['BASS_2', 'KICK_2', 'SAMPLE_1', 'BASS_3'],
  ['SAMPLE_2', 'SAMPLE_3', 'V.LONGSAMPLE', ''],
];

function App() {
  const [isPlaying, setIsPlaying] = useState(false);
  
  const { 
    sendNoteOn,
    sendNoteOff,
    isMidiSupported 
  } = useMidi();
  
  const {
    currentGroup,
    setCurrentGroup,
    activePads,
    setActivePads,
  } = useBeatBoxState();

  // Handle pad clicks
  const handlePadClick = useCallback((row: number, col: number) => {
    const padIndex = row * 4 + col;
    const noteNumber = currentGroup * 16 + padIndex;
    
    setActivePads(prev => {
      const newActive = new Set(prev);
      if (newActive.has(noteNumber)) {
        newActive.delete(noteNumber);
        sendNoteOff(noteNumber);
      } else {
        newActive.add(noteNumber);
        sendNoteOn(noteNumber);
      }
      return newActive;
    });
  }, [currentGroup, setActivePads, sendNoteOn, sendNoteOff]);

  if (!isMidiSupported) {
    return (
      <div className="app">
        <div style={{ padding: 40, textAlign: 'center' }}>
          <h2>Web MIDI Not Supported</h2>
          <p>Please use Chrome, Edge, or Opera for Web MIDI support.</p>
        </div>
      </div>
    );
  }

  return (
    <div className="app">
      {/* Left Sidebar */}
      <nav className="sidebar">
        <div className="sidebar-icon" title="Menu">☰</div>
        <div className="sidebar-icon active" title="Pads">⊞</div>
        <div className="sidebar-icon" title="List">☷</div>
        <div className="sidebar-icon" title="Music">♫</div>
        <div className="sidebar-icon" title="Settings">⚙</div>
      </nav>

      {/* Main Content */}
      <main className="main">
        {/* Top Bar */}
        <div className="top-bar">
          <div className="track-speed">
            <span>TRACK SPEED</span>
            <select defaultValue="120">
              <option value="60">60</option>
              <option value="90">90</option>
              <option value="120">120</option>
              <option value="140">140</option>
              <option value="160">160</option>
            </select>
          </div>
          
          <div className="transport-controls">
            <button 
              className={`transport-btn ${isPlaying ? 'playing' : ''}`}
              onClick={() => setIsPlaying(!isPlaying)}
            >
              {isPlaying ? '⏸' : '▶'}
            </button>
            <button className="transport-btn">⏹</button>
            <button className="transport-btn">⏺</button>
          </div>
          
          <div className="master-volume">
            <span>MASTER VOLUME</span>
            <select defaultValue="80">
              <option value="0">0</option>
              <option value="25">25</option>
              <option value="50">50</option>
              <option value="75">75</option>
              <option value="100">100</option>
            </select>
          </div>
        </div>

        {/* Effect Strip */}
        <div className="effect-strip">
          {[1, 2, 3, 4].map((n) => (
            <div key={n} className="effect-knob">
              <div className="knob-circle" />
              <span className="knob-label">EFFECT {n}</span>
            </div>
          ))}
        </div>

        {/* Content Grid */}
        <div className="content-grid">
          {/* Left Panel: PROJECT, XY, GROUPS */}
          <div className="left-panel">
            <div className="project-header">
              <span>PROJECT</span>
              <span className="edit-icon">✎</span>
            </div>
            
            <div className="xy-control">
              <div className="xy-pad" />
              <span className="xy-label">X/Y</span>
            </div>
            
            <div className="group-selector">
              {[1, 2, 3, 4].map((g) => (
                <button
                  key={g}
                  className={`group-btn ${currentGroup === g - 1 ? 'active' : ''}`}
                  onClick={() => setCurrentGroup(g - 1)}
                >
                  GROUP {g}
                </button>
              ))}
            </div>
            
            <div className="transport-section">
              <button className="transport-btn-large">
                <span>▶</span> LOOP
              </button>
              <button className="transport-btn-large">CHOKE</button>
              <button className="transport-btn-large">SHIFT</button>
            </div>
          </div>

          {/* Right Panel: Pad Grid */}
          <div className="right-panel">
            <div className="pad-grid">
              {PAD_LABELS.map((row, rowIdx) =>
                row.map((label, colIdx) => {
                  const padIndex = rowIdx * 4 + colIdx;
                  const noteNumber = currentGroup * 16 + padIndex;
                  const isActive = activePads.has(noteNumber);
                  const isChord = rowIdx === 0; // First row are CHORD pads (teal)
                  
                  return (
                    <div
                      key={padIndex}
                      className={`pad ${isChord ? 'chord' : ''} ${isActive ? 'active' : ''}`}
                      onClick={() => handlePadClick(rowIdx, colIdx)}
                    >
                      {label && <span className="pad-label">{label}</span>}
                    </div>
                  );
                })
              )}
            </div>
          </div>
        </div>
      </main>
    </div>
  );
}

export default App;