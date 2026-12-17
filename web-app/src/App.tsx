import { useState, useCallback, useEffect } from 'react';
import { useMidi } from './hooks/useMidi';
import { AdvancedSequencerPage } from './components/AdvancedSequencerPage';
import { SamplerPage } from './components/SamplerPage';
import { SettingsPage } from './components/SettingsPage';

// Pad definitions from the app screenshot + firmware note mapping
// Firmware: notes 20-35 for pads (key - 'A' + 20), CC 75-78 for encoders, CC 30-37 for side buttons
const GROUPS = ['GROUP 1', 'GROUP 2', 'GROUP 3', 'GROUP 4'];

const PAD_ROWS = [
  { labels: ['CHORD_1', 'CHORD_2', 'CHORD_3', 'CHORD_4'], notes: [20, 21, 22, 23], type: 'chord' },
  { labels: ['PIANO_1', 'PIANO_2', 'KICK_1', 'BASS_1'], notes: [36, 37, 35, 41], type: 'normal' },
  { labels: ['BASS_2', 'KICK_2', 'SAMPLE_1', 'BASS_3'], notes: [42, 36, 38, 43], type: 'normal' },
  { labels: ['SAMPLE_2', 'SAMPLE_3', 'V.LONGSAMPLE', ''], notes: [39, 40, 44, 45], type: 'normal' },
];

// Encoder CC numbers from firmware (75 + i)
const ENCODER_CCS = [75, 76, 77, 78];
// Side button notes from firmware (key - 'A' + 20 + noteStep * 16)
const SIDE_BUTTON_NOTES = [20, 21, 22, 23]; // shift + 3 side buttons

type ViewType = 'performance' | 'sequencer' | 'sampler' | 'settings';

function App() {
  const [currentView, setCurrentView] = useState<ViewType>('performance');
  const [currentGroup, setCurrentGroup] = useState(0);
  const [isPlaying, setIsPlaying] = useState(false);
  const [activePads, setActivePads] = useState<Set<number>>(new Set());
  const [encoderValues, setEncoderValues] = useState<number[]>([64, 64, 64, 64]);
  const [trackSpeed, setTrackSpeed] = useState(120);
  const [masterVolume, setMasterVolume] = useState(80);
  const [effectValues, setEffectValues] = useState([0, 0, 0, 0]);

  const {
    sendNoteOn,
    sendNoteOff,
    sendControlChange,
    isMidiSupported,
    connectedDevice,
    connectToDevice,
    availableInputs,
    setOnNoteOnCallback,
    setOnNoteOffCallback,
    setOnControlChangeCallback,
  } = useMidi();

  // Handle pad click - send MIDI note based on firmware protocol
  const handlePadClick = useCallback((note: number) => {
    if (activePads.has(note)) {
      sendNoteOff(note);
      setActivePads(prev => {
        const next = new Set(prev);
        next.delete(note);
        return next;
      });
    } else {
      sendNoteOn(note, 127);
      setActivePads(prev => new Set(prev).add(note));
      // Auto-off after 200ms (like a drum hit)
      setTimeout(() => {
        sendNoteOff(note);
        setActivePads(prev => {
          const next = new Set(prev);
          next.delete(note);
          return next;
        });
      }, 200);
    }
  }, [activePads, sendNoteOn, sendNoteOff]);

  // Handle encoder change - send CC from firmware protocol
  const handleEncoderChange = useCallback((encoderIndex: number, value: number) => {
    setEncoderValues(prev => {
      const next = [...prev];
      next[encoderIndex] = value;
      return next;
    });
    sendControlChange(ENCODER_CCS[encoderIndex], value);
  }, [sendControlChange]);

  // Handle effect knob change
  const handleEffectChange = useCallback((effectIndex: number, value: number) => {
    setEffectValues(prev => {
      const next = [...prev];
      next[effectIndex] = value;
      return next;
    });
    // Effects use CC 75-78 with offset when shift is pressed (firmware line 286)
    sendControlChange(ENCODER_CCS[effectIndex], value);
  }, [sendControlChange]);

  // Handle side button press
  const handleSideButton = useCallback((note: number) => {
    sendNoteOn(note, 127);
    setTimeout(() => sendNoteOff(note), 200);
  }, [sendNoteOn, sendNoteOff]);

  // Set up MIDI input callbacks for hardware sync
  useEffect(() => {
    setOnNoteOnCallback((note: number, velocity: number) => {
      // Handle note on from hardware - update UI state
      console.log(`Hardware Note On: ${note} vel ${velocity}`);
      setActivePads(prev => new Set(prev).add(note));
    });

    setOnNoteOffCallback((note: number) => {
      // Handle note off from hardware - update UI state
      console.log(`Hardware Note Off: ${note}`);
      setActivePads(prev => {
        const next = new Set(prev);
        next.delete(note);
        return next;
      });
    });

    setOnControlChangeCallback((controller: number, value: number) => {
      // Handle control change from hardware - update encoder values
      console.log(`Hardware CC: ${controller} = ${value}`);
      
      // Map controller numbers to encoder indices (assuming CC 75-78 for encoders)
      if (controller >= 75 && controller <= 78) {
        const encoderIndex = controller - 75;
        setEncoderValues(prev => {
          const next = [...prev];
          next[encoderIndex] = value;
          return next;
        });
      }
    });

    return () => {
      // Cleanup callbacks on unmount
      setOnNoteOnCallback(null);
      setOnNoteOffCallback(null);
      setOnControlChangeCallback(null);
    };
  }, [setOnNoteOnCallback, setOnNoteOffCallback, setOnControlChangeCallback]);

  if (!isMidiSupported) {
    return (
      <div className="app">
        <div style={{ padding: 40, textAlign: 'center', background: '#f0d860', minHeight: '100vh' }}>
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
        <div 
          className={`sidebar-icon ${currentView === 'performance' ? 'active' : ''}`} 
          title="Performance"
          onClick={() => setCurrentView('performance')}
        >
          ⊞
        </div>
        <div 
          className={`sidebar-icon ${currentView === 'sequencer' ? 'active' : ''}`} 
          title="Sequencer"
          onClick={() => setCurrentView('sequencer')}
        >
          ☷
        </div>
        <div 
          className={`sidebar-icon ${currentView === 'sampler' ? 'active' : ''}`} 
          title="Sampler"
          onClick={() => setCurrentView('sampler')}
        >
          ♫
        </div>
        <div 
          className={`sidebar-icon ${currentView === 'settings' ? 'active' : ''}`} 
          title="Settings"
          onClick={() => setCurrentView('settings')}
        >
          ⚙
        </div>
      </nav>

      {/* Main Content */}
      <main className="main">
        {currentView === 'performance' && (
          <>
            {/* Top Bar */}
            <div className="top-bar">
              <div className="track-speed">
                <span>TRACK SPEED</span>
                <select value={trackSpeed} onChange={(e) => setTrackSpeed(Number(e.target.value))}>
                  {[60, 90, 120, 140, 160].map(v => (
                    <option key={v} value={v}>{v}</option>
                  ))}
                </select>
              </div>

              <div className="transport-controls">
                <button
                  className={`transport-btn ${isPlaying ? 'playing' : ''}`}
                  onClick={() => setIsPlaying(!isPlaying)}
                >
                  {isPlaying ? '⏸' : '▶'}
                </button>
                <button className="transport-btn" onClick={() => setIsPlaying(false)}>⏹</button>
                <button className="transport-btn">⏺</button>
              </div>

              <div className="master-volume">
                <span>MASTER VOLUME</span>
                <select value={masterVolume} onChange={(e) => {
                  setMasterVolume(Number(e.target.value));
                  sendControlChange(7, Number(e.target.value)); // CC 7 = master volume
                }}>
                  {[0, 25, 50, 75, 100].map(v => (
                    <option key={v} value={v}>{v}</option>
                  ))}
                </select>
              </div>
            </div>

            {/* Effect Strip */}
            <div className="effect-strip">
              {[0, 1, 2, 3].map((i) => (
                <div key={i} className="effect-knob">
                  <input
                    type="range"
                    className="knob-slider"
                    min="0"
                    max="127"
                    value={effectValues[i]}
                    onChange={(e) => handleEffectChange(i, Number(e.target.value))}
                  />
                  <span className="knob-label">EFFECT {i + 1}</span>
                </div>
              ))}
            </div>

            {/* Content Grid */}
            <div className="content-grid">
              {/* Left Panel */}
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
                  {GROUPS.map((group, idx) => (
                    <button
                      key={idx}
                      className={`group-btn ${currentGroup === idx ? 'active' : ''}`}
                      onClick={() => setCurrentGroup(idx)}
                    >
                      {group}
                    </button>
                  ))}
                </div>

                <div className="transport-section">
                  <button className="transport-btn-large" onClick={() => handleSideButton(SIDE_BUTTON_NOTES[0])}>
                    <span>▶</span> LOOP
                  </button>
                  <button className="transport-btn-large" onClick={() => handleSideButton(SIDE_BUTTON_NOTES[1])}>
                    CHOKE
                  </button>
                  <button className="transport-btn-large" onClick={() => handleSideButton(SIDE_BUTTON_NOTES[2])}>
                    SHIFT
                  </button>
                </div>
              </div>

              {/* Right Panel: Pad Grid */}
              <div className="right-panel">
                <div className="pad-grid">
                  {PAD_ROWS.map((row, rowIdx) =>
                    row.labels.map((label, colIdx) => {
                      if (!label) return <div key={`${rowIdx}-${colIdx}`} className="pad empty" />;

                      const note = row.notes[colIdx];
                      const isActive = activePads.has(note);
                      const isChord = row.type === 'chord';

                      return (
                        <div
                          key={`${rowIdx}-${colIdx}`}
                          className={`pad ${isChord ? 'chord' : ''} ${isActive ? 'active' : ''}`}
                          onClick={() => handlePadClick(note)}
                        >
                          <span className="pad-label">{label}</span>
                        </div>
                      );
                    })
                  )}
                </div>

                {/* Encoder controls (4 knobs from firmware) */}
                <div className="encoder-row">
                  {[0, 1, 2, 3].map((i) => (
                    <div key={i} className="encoder-control">
                      <input
                        type="range"
                        min="0"
                        max="127"
                        value={encoderValues[i]}
                        onChange={(e) => handleEncoderChange(i, Number(e.target.value))}
                        className="encoder-slider"
                      />
                      <span className="encoder-label">ENC {i + 1}</span>
                    </div>
                  ))}
                </div>
              </div>
            </div>
          </>
        )}

        {currentView === 'sequencer' && (
          <AdvancedSequencerPage 
            currentGroup={currentGroup}
            isPlaying={isPlaying}
            setIsPlaying={setIsPlaying}
            trackSpeed={trackSpeed}
            setTrackSpeed={setTrackSpeed}
          />
        )}

        {currentView === 'sampler' && (
          <SamplerPage />
        )}

        {currentView === 'settings' && (
          <SettingsPage 
            availableInputs={availableInputs}
            connectedDevice={connectedDevice}
            connectToDevice={connectToDevice}
          />
        )}

        {/* MIDI Device Status */}
        <div className="midi-status-bar">
          <span className={`status-dot ${connectedDevice ? 'connected' : ''}`} />
          <span>
            {connectedDevice
              ? `Connected: ${connectedDevice.name || 'MIDI Device'}`
              : availableInputs.length > 0
                ? `Available: ${availableInputs.map(d => d.name).join(', ')}`
                : 'No MIDI devices found'}
          </span>
          {availableInputs.length > 0 && !connectedDevice && (
            <button className="connect-btn" onClick={() => connectToDevice(availableInputs[0].id)}>
              Connect
            </button>
          )}
        </div>
      </main>
    </div>
  );
}

export default App;