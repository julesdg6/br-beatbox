import { useState, useEffect, useCallback } from 'react';
import PadGrid from './components/PadGrid';
import Sequencer from './components/Sequencer';
import MidiControls from './components/MidiControls';
import GroupSelector from './components/GroupSelector';
import { useMidi } from './hooks/useMidi';
import { useBeatBoxState } from './hooks/useBeatBoxState';

function App() {
  const [activeTab, setActiveTab] = useState('performance');
  
  const { 
    midiAccess, 
    connectedDevice, 
    connectToDevice, 
    disconnectFromDevice,
    sendNoteOn,
    sendNoteOff,
    isMidiSupported 
  } = useMidi();
  
  const {
    currentGroup,
    setCurrentGroup,
    activePads,
    setActivePads,
    sequencerState,
    setSequencerState,
    savePattern
  } = useBeatBoxState();

  const [isPlaying, setIsPlaying] = useState(false);
  const [currentStep, setCurrentStep] = useState(0);

  // Handle pad clicks
  const handlePadClick = useCallback((padIndex: number, group: number) => {
    const noteNumber = group * 16 + padIndex;
    
    // Toggle pad active state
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
  }, [setActivePads, sendNoteOn, sendNoteOff]);

  // Handle sequencer step clicks
  const handleSeqStepClick = useCallback((step: number) => {
    setSequencerState(prev => ({
      ...prev,
      steps: prev.steps.map((s, i) => i === step ? !s : s)
    }));
  }, [setSequencerState]);

  // Handle MIDI device connection
  const handleDeviceConnect = useCallback(async (deviceId: string) => {
    try {
      await connectToDevice(deviceId);
    } catch (error) {
      console.error('Failed to connect to device:', error);
    }
  }, [connectToDevice]);

  // Sequencer playback logic
  useEffect(() => {
    if (!isPlaying) return;

    const interval = setInterval(() => {
      setCurrentStep(prev => {
        const nextStep = (prev + 1) % 16;
        
        // Trigger notes for active steps in current group
        if (sequencerState.steps[nextStep]) {
          const noteNumber = currentGroup * 16 + nextStep;
          sendNoteOn(noteNumber);
          
          // Auto-off after short duration
          setTimeout(() => sendNoteOff(noteNumber), 100);
        }
        
        return nextStep;
      });
    }, sequencerState.tempo ? 60000 / sequencerState.tempo / 4 : 500);

    return () => clearInterval(interval);
  }, [isPlaying, currentGroup, sequencerState, sendNoteOn, sendNoteOff]);

  if (!isMidiSupported) {
    return (
      <div className="App">
        <div className="header">
          <h1>BR-BeatBox</h1>
        </div>
        <div className="main-content">
          <div className="midi-panel">
            <h3>Web MIDI Not Supported</h3>
            <p>Your browser does not support the Web MIDI API. Please use a modern browser like Chrome, Edge, or Opera.</p>
          </div>
        </div>
      </div>
    );
  }

  return (
    <div className="App">
      <header className="header">
        <h1>BR-BeatBox</h1>
        <div className="midi-status">
          <div className={`status-indicator ${connectedDevice ? 'connected' : ''}`}></div>
          <span>{connectedDevice ? connectedDevice.name : 'No Device'}</span>
        </div>
      </header>

      <main className="main-content">
        {/* Page navigation tabs */}
        <div className="page-tabs">
          <button 
            className={`tab ${activeTab === 'performance' ? 'active' : ''}`}
            onClick={() => setActiveTab('performance')}
          >
            Performance
          </button>
          <button 
            className={`tab ${activeTab === 'sequencer' ? 'active' : ''}`}
            onClick={() => setActiveTab('sequencer')}
          >
            Sequencer
          </button>
          <button 
            className={`tab ${activeTab === 'midi' ? 'active' : ''}`}
            onClick={() => setActiveTab('midi')}
          >
            MIDI Settings
          </button>
        </div>

        {/* Performance Page */}
        {activeTab === 'performance' && (
          <div className="performance-page">
            <GroupSelector 
              currentGroup={currentGroup}
              onGroupChange={setCurrentGroup}
            />
            
            <div className="pad-grid-container">
              <PadGrid 
                activePads={activePads}
                onPadClick={handlePadClick}
              />
            </div>
          </div>
        )}

        {/* Sequencer Page */}
        {activeTab === 'sequencer' && (
          <div className="sequencer-page">
            <div className="sequencer-container">
              <Sequencer
                sequencerState={sequencerState}
                currentStep={currentStep}
                isPlaying={isPlaying}
                onStepClick={handleSeqStepClick}
                onPlayPause={() => setIsPlaying(!isPlaying)}
                onSavePattern={savePattern}
              />
            </div>
          </div>
        )}

        {/* MIDI Settings Page */}
        {activeTab === 'midi' && (
          <div className="midi-panel">
            <h3>MIDI Devices</h3>
            <MidiControls
              midiAccess={midiAccess}
              connectedDevice={connectedDevice}
              onDeviceConnect={handleDeviceConnect}
              onDeviceDisconnect={disconnectFromDevice}
            />
          </div>
        )}
      </main>
    </div>
  );
}

export default App;