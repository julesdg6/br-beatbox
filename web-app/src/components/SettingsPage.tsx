import { useState, useEffect } from 'react';

interface SettingsPageProps {
  availableInputs: any[];
  connectedDevice: any | null;
  connectToDevice: (deviceId: string) => void;
}

export function SettingsPage({ availableInputs, connectedDevice, connectToDevice }: SettingsPageProps) {
  const [selectedInputId, setSelectedInputId] = useState<string>('');
  const [autoConnect, setAutoConnect] = useState<boolean>(true);
  const [midiChannel, setMidiChannel] = useState<number>(0);

  useEffect(() => {
    // Load settings from localStorage
    const saved = localStorage.getItem('br-beatbox-settings');
    if (saved) {
      const settings = JSON.parse(saved);
      setSelectedInputId(settings.selectedInputId || '');
      setAutoConnect(settings.autoConnect !== false);
      setMidiChannel(settings.midiChannel || 0);
    }

    // Auto-connect to last used device if enabled
    if (autoConnect && selectedInputId && !connectedDevice) {
      connectToDevice(selectedInputId);
    }
  }, []);

  const handleDeviceSelect = (deviceId: string) => {
    setSelectedInputId(deviceId);
    saveSettings({ selectedInputId: deviceId, autoConnect, midiChannel });
    
    if (deviceId && !connectedDevice) {
      connectToDevice(deviceId);
    }
  };

  const handleAutoConnectChange = (value: boolean) => {
    setAutoConnect(value);
    saveSettings({ selectedInputId, autoConnect: value, midiChannel });
  };

  const handleMidiChannelChange = (channel: number) => {
    setMidiChannel(channel);
    saveSettings({ selectedInputId, autoConnect, midiChannel: channel });
  };

  const saveSettings = (settings: any) => {
    localStorage.setItem('br-beatbox-settings', JSON.stringify(settings));
  };

  return (
    <div className="settings-page">
      <div className="settings-header">
        <h2>Settings</h2>
        <p>Configure MIDI devices and app preferences</p>
      </div>

      <div className="settings-section">
        <h3>MIDI Device Configuration</h3>
        
        <div className="setting-item">
          <label htmlFor="midi-input">MIDI Input Device:</label>
          <select 
            id="midi-input"
            value={selectedInputId} 
            onChange={(e) => handleDeviceSelect(e.target.value)}
            className="setting-select"
          >
            <option value="">-- Select Device --</option>
            {availableInputs.map((input: any) => (
              <option key={input.id} value={input.id}>
                {input.name || input.manufacturer || 'Unknown Device'}
              </option>
            ))}
          </select>
        </div>

        <div className="setting-item">
          <label className="setting-label">
            <input
              type="checkbox"
              checked={autoConnect}
              onChange={(e) => handleAutoConnectChange(e.target.checked)}
            />
            Auto-connect to last used device
          </label>
        </div>

        <div className="setting-item">
          <label htmlFor="midi-channel">MIDI Channel:</label>
          <select 
            id="midi-channel"
            value={midiChannel} 
            onChange={(e) => handleMidiChannelChange(Number(e.target.value))}
            className="setting-select"
          >
            {Array.from({ length: 16 }, (_, i) => (
              <option key={i} value={i}>Channel {i + 1}</option>
            ))}
          </select>
        </div>

        <div className="connection-status">
          <span className={`status-dot ${connectedDevice ? 'connected' : ''}`} />
          <span>
            {connectedDevice 
              ? `Connected: ${connectedDevice.name || 'MIDI Device'}`
              : 'Not connected'}
          </span>
        </div>
      </div>

      <div className="settings-section">
        <h3>About</h3>
        <div className="about-info">
          <p><strong>BR-BeatBox Web App</strong></p>
          <p>Version: 1.0.0</p>
          <p>A web-based companion app for the BR-BeatBox MIDI controller.</p>
          <p>
            <a href="https://github.com/julesdg6/br-beatbox" target="_blank" rel="noopener noreferrer">
              GitHub Repository
            </a>
          </p>
        </div>
      </div>

      <div className="settings-section">
        <h3>Keyboard Shortcuts</h3>
        <div className="shortcuts-list">
          <div className="shortcut-item">
            <kbd>1-4</kbd> Switch between Performance, Sequencer, Sampler, Settings
          </div>
          <div className="shortcut-item">
            <kbd>Space</kbd> Play/Stop sequencer
          </div>
        </div>
      </div>
    </div>
  );
}