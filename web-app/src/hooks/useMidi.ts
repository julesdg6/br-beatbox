import { useState, useEffect } from 'react';

interface MidiDevice {
  id: string;
  name: string;
  manufacturer?: string;
  state: string;
}

interface UseMidiReturn {
  midiAccess: MIDIAccess | null;
  connectedDevice: MIDIInput | null;
  connectToDevice: (deviceId: string) => Promise<void>;
  disconnectFromDevice: () => void;
  sendNoteOn: (note: number, velocity?: number) => void;
  sendNoteOff: (note: number) => void;
  sendControlChange: (controller: number, value: number) => void;
  isMidiSupported: boolean;
  availableInputs: MidiDevice[];
  onNoteOn: ((note: number, velocity: number) => void) | null;
  onNoteOff: ((note: number) => void) | null;
  onControlChange: ((controller: number, value: number) => void) | null;
  setOnNoteOnCallback: (callback: ((note: number, velocity: number) => void) | null) => void;
  setOnNoteOffCallback: (callback: ((note: number) => void) | null) => void;
  setOnControlChangeCallback: (callback: ((controller: number, value: number) => void) | null) => void;
}

export const useMidi = (): UseMidiReturn => {
  const [midiAccess, setMidiAccess] = useState<MIDIAccess | null>(null);
  const [connectedDevice, setConnectedDevice] = useState<MIDIInput | null>(null);
  const [availableInputs, setAvailableInputs] = useState<MidiDevice[]>([]);
  const [isMidiSupported, setIsMidiSupported] = useState(false);
  
  // Callbacks for incoming MIDI messages
  const [onNoteOn, setOnNoteOn] = useState<((note: number, velocity: number) => void) | null>(null);
  const [onNoteOff, setOnNoteOff] = useState<((note: number) => void) | null>(null);
  const [onControlChange, setOnControlChange] = useState<((controller: number, value: number) => void) | null>(null);

  useEffect(() => {
    // Check if Web MIDI is supported
    if (navigator.requestMIDIAccess) {
      setIsMidiSupported(true);
      
      navigator.requestMIDIAccess({ sysex: true })
        .then((access: MIDIAccess) => {
          setMidiAccess(access);
          updateAvailableInputs(access);
          
          // Listen for device changes
          access.onstatechange = () => {
            updateAvailableInputs(access);
          };
        })
        .catch((error: Error) => {
          console.error('Failed to access MIDI:', error);
          setIsMidiSupported(false);
        });
    } else {
      setIsMidiSupported(false);
    }

    return () => {
      // Cleanup on unmount
      if (connectedDevice) {
        connectedDevice.onmidimessage = null;
      }
    };
  }, []);

  const updateAvailableInputs = (access: MIDIAccess) => {
    const inputs: MidiDevice[] = [];
    for (const input of access.inputs.values()) {
      inputs.push({
        id: input.id,
        name: input.name || 'Unknown Device',
        manufacturer: input.manufacturer || undefined,
        state: input.state
      });
    }
    setAvailableInputs(inputs);
  };

  const connectToDevice = async (deviceId: string): Promise<void> => {
    if (!midiAccess) {
      throw new Error('MIDI access not available');
    }

    const input = midiAccess.inputs.get(deviceId);
    if (!input) {
      throw new Error('Device not found');
    }

    // Disconnect from previous device
    if (connectedDevice) {
      connectedDevice.onmidimessage = null;
    }

    // Set up message handler
    input.onmidimessage = (event: MIDIMessageEvent) => {
      handleMidiMessage(event);
    };

    setConnectedDevice(input);
  };

  const disconnectFromDevice = (): void => {
    if (connectedDevice) {
      connectedDevice.onmidimessage = null;
      setConnectedDevice(null);
    }
  };

  const handleMidiMessage = (event: MIDIMessageEvent): void => {
    if (!event.data || event.data.length < 3) return;

    const [status, data1, data2] = event.data;
    const command = status & 0xf0;
    const channel = status & 0x0f;

    // Handle different MIDI message types
    switch (command) {
      case 0x90: // Note On
        if (data2 > 0) {
          console.log(`Note On: Ch${channel + 1} Note${data1} Vel${data2}`);
          if (onNoteOn) {
            onNoteOn(data1, data2);
          }
        }
        break;
        
      case 0x80: // Note Off
        console.log(`Note Off: Ch${channel + 1} Note${data1}`);
        if (onNoteOff) {
          onNoteOff(data1);
        }
        break;
        
      case 0xb0: // Control Change
        console.log(`CC: Ch${channel + 1} Controller${data1} Value${data2}`);
        if (onControlChange) {
          onControlChange(data1, data2);
        }
        break;
        
      case 0xf0: // SysEx
        console.log('SysEx message received');
        // Handle system exclusive messages
        break;
        
      default:
        console.log(`Unknown MIDI message: ${status.toString(16)} ${data1} ${data2}`);
    }
  };

  const sendNoteOn = (note: number, velocity: number = 100): void => {
    if (connectedDevice) {
      // Send Note On message (0x90 + channel 0)
      // Note: MIDIInput doesn't have send method in some TypeScript definitions
      // We'll use the connected device's send method if available
      const device = connectedDevice as any;
      if (device.send) {
        device.send([0x90, note, velocity]);
      }
    }
  };

  const sendNoteOff = (note: number): void => {
    if (connectedDevice) {
      // Send Note Off message (0x80 + channel 0)
      const device = connectedDevice as any;
      if (device.send) {
        device.send([0x80, note, 0]);
      }
    }
  };

  const sendControlChange = (controller: number, value: number): void => {
    if (connectedDevice) {
      // Send Control Change message (0xB0 + channel 0)
      const device = connectedDevice as any;
      if (device.send) {
        device.send([0xb0, controller, value]);
      }
    }
  };

  // Setter functions for callbacks
  const setOnNoteOnCallback = (callback: ((note: number, velocity: number) => void) | null) => {
    setOnNoteOn(() => callback);
  };

  const setOnNoteOffCallback = (callback: ((note: number) => void) | null) => {
    setOnNoteOff(() => callback);
  };

  const setOnControlChangeCallback = (callback: ((controller: number, value: number) => void) | null) => {
    setOnControlChange(() => callback);
  };

  return {
    midiAccess,
    connectedDevice,
    connectToDevice,
    disconnectFromDevice,
    sendNoteOn,
    sendNoteOff,
    sendControlChange,
    isMidiSupported,
    availableInputs,
    onNoteOn,
    onNoteOff,
    onControlChange,
    setOnNoteOnCallback,
    setOnNoteOffCallback,
    setOnControlChangeCallback
  };
};