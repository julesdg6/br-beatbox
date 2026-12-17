import { useState, useRef, useEffect } from 'react';

interface SampleEditorProps {
  sample: { name: string; url: string };
  onSave: (trimmedBlob: Blob) => void;
  onClose: () => void;
}

export function SampleEditor({ sample, onSave, onClose }: SampleEditorProps) {
  const [audioBuffer, setAudioBuffer] = useState<AudioBuffer | null>(null);
  const [trimStart, setTrimStart] = useState(0);
  const [trimEnd, setTrimEnd] = useState(1);
  const [isPlaying, setIsPlaying] = useState(false);
  const canvasRef = useRef<HTMLCanvasElement>(null);
  const audioContextRef = useRef<AudioContext | null>(null);
  const sourceNodeRef = useRef<AudioBufferSourceNode | null>(null);

  useEffect(() => {
    loadAudio();
    return () => {
      if (sourceNodeRef.current) {
        sourceNodeRef.current.stop();
      }
    };
  }, [sample.url]);

  const loadAudio = async () => {
    try {
      const response = await fetch(sample.url);
      const arrayBuffer = await response.arrayBuffer();
      
      if (!audioContextRef.current) {
        audioContextRef.current = new AudioContext();
      }
      
      const buffer = await audioContextRef.current.decodeAudioData(arrayBuffer);
      setAudioBuffer(buffer);
      setTrimEnd(buffer.duration);
      drawWaveform(buffer);
    } catch (error) {
      console.error('Error loading audio:', error);
    }
  };

  const drawWaveform = (buffer: AudioBuffer) => {
    const canvas = canvasRef.current;
    if (!canvas) return;

    const ctx = canvas.getContext('2d');
    if (!ctx) return;

    const width = canvas.width;
    const height = canvas.height;
    const data = buffer.getChannelData(0);
    const step = Math.ceil(data.length / width);
    const amp = height / 2;

    ctx.clearRect(0, 0, width, height);
    ctx.beginPath();
    ctx.strokeStyle = '#489090';
    ctx.lineWidth = 1;

    for (let i = 0; i < width; i++) {
      let min = 1.0;
      let max = -1.0;
      
      for (let j = 0; j < step; j++) {
        const datum = data[(i * step) + j];
        if (datum < min) min = datum;
        if (datum > max) max = datum;
      }

      ctx.moveTo(i, (1 + min) * amp);
      ctx.lineTo(i, (1 + max) * amp);
    }

    ctx.stroke();

    // Draw trim regions
    const startX = (trimStart / buffer.duration) * width;
    const endX = (trimEnd / buffer.duration) * width;

    ctx.fillStyle = 'rgba(240, 96, 72, 0.3)';
    ctx.fillRect(0, 0, startX, height);
    ctx.fillRect(endX, 0, width - endX, height);

    ctx.strokeStyle = '#f06048';
    ctx.lineWidth = 2;
    ctx.beginPath();
    ctx.moveTo(startX, 0);
    ctx.lineTo(startX, height);
    ctx.moveTo(endX, 0);
    ctx.lineTo(endX, height);
    ctx.stroke();
  };

  const handleTrimStartChange = (e: React.ChangeEvent<HTMLInputElement>) => {
    const value = parseFloat(e.target.value);
    setTrimStart(value);
    if (audioBuffer) drawWaveform(audioBuffer);
  };

  const handleTrimEndChange = (e: React.ChangeEvent<HTMLInputElement>) => {
    const value = parseFloat(e.target.value);
    setTrimEnd(value);
    if (audioBuffer) drawWaveform(audioBuffer);
  };

  const playPreview = () => {
    if (!audioBuffer || !audioContextRef.current) return;

    if (sourceNodeRef.current) {
      sourceNodeRef.current.stop();
    }

    const source = audioContextRef.current.createBufferSource();
    source.buffer = audioBuffer;
    source.connect(audioContextRef.current.destination);
    
    source.start(0, trimStart, trimEnd - trimStart);
    setIsPlaying(true);
    
    source.onended = () => {
      setIsPlaying(false);
    };
    
    sourceNodeRef.current = source;
  };

  const saveTrimmed = () => {
    if (!audioBuffer || !audioContextRef.current) return;

    const offlineCtx = new OfflineAudioContext(
      audioBuffer.numberOfChannels,
      Math.ceil((trimEnd - trimStart) * audioBuffer.sampleRate),
      audioBuffer.sampleRate
    );

    const source = offlineCtx.createBufferSource();
    source.buffer = audioBuffer;
    source.connect(offlineCtx.destination);
    source.start(0, trimStart, trimEnd - trimStart);

    offlineCtx.startRendering().then(renderedBuffer => {
      // Convert to WAV blob
      const wavBlob = audioBufferToWav(renderedBuffer);
      onSave(wavBlob);
    });
  };

  const audioBufferToWav = (buffer: AudioBuffer): Blob => {
    const length = buffer.length * buffer.numberOfChannels * 2 + 44;
    const arrayBuffer = new ArrayBuffer(length);
    const view = new DataView(arrayBuffer);
    const channels = [];
    let offset = 0;
    let pos = 0;

    const setUint16 = (data: number) => {
      view.setUint16(pos, data, true);
      pos += 2;
    };

    const setUint32 = (data: number) => {
      view.setUint32(pos, data, true);
      pos += 4;
    };

    // Write WAV header
    setUint32(0x46464952); // "RIFF"
    setUint32(length - 8); // file length - 8
    setUint32(0x45564157); // "WAVE"

    setUint32(0x20746d66); // "fmt " chunk
    setUint32(16); // length = 16
    setUint16(1); // PCM (uncompressed)
    setUint16(buffer.numberOfChannels);
    setUint32(buffer.sampleRate);
    setUint32(buffer.sampleRate * 2 * buffer.numberOfChannels);
    setUint16(buffer.numberOfChannels * 2);
    setUint16(16); // 16-bit

    setUint32(0x61746164); // "data" chunk
    setUint32(length - pos - 4);

    // Write interleaved data
    for (let i = 0; i < buffer.numberOfChannels; i++) {
      channels.push(buffer.getChannelData(i));
    }

    while (pos < length) {
      for (let i = 0; i < buffer.numberOfChannels; i++) {
        let sample = Math.max(-1, Math.min(1, channels[i][offset]));
        sample = sample < 0 ? sample * 0x8000 : sample * 0x7FFF;
        view.setInt16(pos, sample, true);
        pos += 2;
      }
      offset++;
    }

    return new Blob([arrayBuffer], { type: 'audio/wav' });
  };

  if (!audioBuffer) {
    return <div>Loading audio...</div>;
  }

  return (
    <div className="sample-editor">
      <div className="editor-header">
        <h3>Edit Sample: {sample.name}</h3>
        <button className="close-btn" onClick={onClose}>✕</button>
      </div>

      <div className="waveform-container">
        <canvas ref={canvasRef} width={800} height={200} className="waveform-canvas" />
      </div>

      <div className="trim-controls">
        <div className="trim-slider">
          <label>Start: {trimStart.toFixed(2)}s</label>
          <input
            type="range"
            min="0"
            max={audioBuffer.duration}
            step="0.01"
            value={trimStart}
            onChange={handleTrimStartChange}
          />
        </div>

        <div className="trim-slider">
          <label>End: {trimEnd.toFixed(2)}s</label>
          <input
            type="range"
            min="0"
            max={audioBuffer.duration}
            step="0.01"
            value={trimEnd}
            onChange={handleTrimEndChange}
          />
        </div>

        <div className="duration-display">
          Duration: {(trimEnd - trimStart).toFixed(2)}s / {audioBuffer.duration.toFixed(2)}s
        </div>
      </div>

      <div className="editor-actions">
        <button 
          className="preview-btn"
          onClick={playPreview}
          disabled={isPlaying}
        >
          {isPlaying ? '⏸ Playing...' : '▶ Preview Trim'}
        </button>
        
        <button 
          className="save-trim-btn"
          onClick={saveTrimmed}
        >
          💾 Save Trimmed Sample
        </button>
        
        <button 
          className="cancel-btn"
          onClick={onClose}
        >
          Cancel
        </button>
      </div>
    </div>
  );
}