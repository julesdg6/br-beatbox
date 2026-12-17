import React from 'react';

interface MidiControlsProps {
  midiAccess: MIDIAccess | null;
  connectedDevice: MIDIInput | null;
  onDeviceConnect: (deviceId: string) => void;
  onDeviceDisconnect: () => void;
}

const MidiControls: React.FC<MidiControlsProps> = ({
  midiAccess,
  connectedDevice,
  onDeviceConnect,
  onDeviceDisconnect
}) => {
  if (!midiAccess) {
    return <div>No MIDI access available</div>;
  }

  const inputs = Array.from(midiAccess.inputs.values());
  const outputs = Array.from(midiAccess.outputs.values());

  return (
    <div className="midi-device-list">
      <h4>Input Devices:</h4>
      {inputs.length === 0 ? (
        <p>No MIDI input devices found</p>
      ) : (
        inputs.map((input) => (
          <div
            key={input.id}
            className={`device-item ${connectedDevice?.id === input.id ? 'connected' : ''}`}
            onClick={() => onDeviceConnect(input.id)}
          >
            <div>{input.name || 'Unknown Device'}</div>
            <small>{input.manufacturer || 'Unknown Manufacturer'}</small>
            {connectedDevice?.id === input.id && (
              <button
                className="button secondary"
                onClick={(e) => {
                  e.stopPropagation();
                  onDeviceDisconnect();
                }}
                style={{ marginTop: '0.5rem', fontSize: '0.8rem', padding: '0.25rem 0.5rem' }}
              >
                Disconnect
              </button>
            )}
          </div>
        ))
      )}
      
      {outputs.length > 0 && (
        <>
          <h4 style={{ marginTop: '1rem' }}>Output Devices:</h4>
          {outputs.map((output) => (
            <div key={output.id} className="device-item">
              <div>{output.name || 'Unknown Output'}</div>
              <small>{output.manufacturer || 'Unknown Manufacturer'}</small>
            </div>
          ))}
        </>
      )}
    </div>
  );
};

export default MidiControls;