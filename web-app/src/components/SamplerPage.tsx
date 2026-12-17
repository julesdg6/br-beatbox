import { useState, useRef } from 'react';
import { FileManager } from './FileManager';
import { SampleEditor } from './SampleEditor';

export function SamplerPage() {
  const [samples, setSamples] = useState<Array<{ name: string; url: string; duration: number }>>([]);
  const [isRecording, setIsRecording] = useState(false);
  const [recordingTime, setRecordingTime] = useState(0);
  const [editingSample, setEditingSample] = useState<{ name: string; url: string } | null>(null);
  const mediaRecorderRef = useRef<MediaRecorder | null>(null);
  const chunksRef = useRef<Blob[]>([]);

  const startRecording = async () => {
    try {
      const stream = await navigator.mediaDevices.getUserMedia({ audio: true });
      const mediaRecorder = new MediaRecorder(stream);
      mediaRecorderRef.current = mediaRecorder;
      chunksRef.current = [];

      mediaRecorder.ondataavailable = (e) => {
        if (e.data.size > 0) {
          chunksRef.current.push(e.data);
        }
      };

      mediaRecorder.onstop = () => {
        const blob = new Blob(chunksRef.current, { type: 'audio/webm' });
        const url = URL.createObjectURL(blob);
        const name = `Sample ${samples.length + 1}`;
        
        setSamples(prev => [...prev, { name, url, duration: recordingTime }]);
        stream.getTracks().forEach(track => track.stop());
      };

      mediaRecorder.start();
      setIsRecording(true);
      
      // Update recording time
      const interval = setInterval(() => {
        setRecordingTime(prev => prev + 1);
      }, 1000);

      // Stop after 10 seconds max
      setTimeout(() => {
        if (mediaRecorderRef.current && mediaRecorderRef.current.state === 'recording') {
          mediaRecorderRef.current.stop();
          setIsRecording(false);
          setRecordingTime(0);
          clearInterval(interval);
        }
      }, 10000);

    } catch (error) {
      console.error('Error accessing microphone:', error);
      alert('Could not access microphone. Please check permissions.');
    }
  };

  const stopRecording = () => {
    if (mediaRecorderRef.current && mediaRecorderRef.current.state === 'recording') {
      mediaRecorderRef.current.stop();
      setIsRecording(false);
      setRecordingTime(0);
    }
  };

  const deleteSample = (index: number) => {
    setSamples(prev => prev.filter((_, i) => i !== index));
  };

  return (
    <div className="sampler-page">
      <div className="sampler-header">
        <h2>Sampler</h2>
        <p>Record and manage samples for your pads</p>
      </div>

      <div className="recording-section">
        <div className="record-controls">
          {!isRecording ? (
            <button className="record-btn" onClick={startRecording}>
              🎤 Start Recording
            </button>
          ) : (
            <button className="stop-record-btn" onClick={stopRecording}>
              ⏹ Stop Recording ({recordingTime}s)
            </button>
          )}
        </div>
        
        {isRecording && (
          <div className="recording-indicator">
            <div className="recording-dot"></div>
            <span>Recording... {recordingTime}s / 10s</span>
          </div>
        )}
      </div>

      <div className="samples-section">
        <h3>Sample Library ({samples.length})</h3>
        {samples.length === 0 ? (
          <p>No samples recorded yet. Click "Start Recording" to add your first sample.</p>
        ) : (
          <div className="samples-grid">
            {samples.map((sample, index) => (
              <div key={index} className="sample-card">
                <div className="sample-info">
                  <h4>{sample.name}</h4>
                  <p>Duration: {sample.duration}s</p>
                </div>
                <div className="sample-controls">
                  <audio controls src={sample.url} className="sample-audio" />
                  <button 
                    className="edit-btn"
                    onClick={() => setEditingSample({ name: sample.name, url: sample.url })}
                  >
                    ✂️ Edit
                  </button>
                  <button 
                    className="delete-btn"
                    onClick={() => deleteSample(index)}
                  >
                    🗑️ Delete
                  </button>
                </div>
              </div>
            ))}
          </div>
        )}
      </div>

      <div className="sample-assignment">
        <h3>Assign Samples to Pads</h3>
        <p>Select a sample and click on a pad in the Performance view to assign it.</p>
        <div className="assignment-info">
          <p>💡 Tip: You can record multiple samples and assign them to different pads for varied performances.</p>
        </div>
      </div>

      <FileManager />

      {editingSample && (
        <SampleEditor
          sample={editingSample}
          onSave={(trimmedBlob) => {
            // Create new sample from trimmed blob
            const url = URL.createObjectURL(trimmedBlob);
            const newName = `${editingSample.name} (Trimmed)`;
            setSamples(prev => [...prev, { name: newName, url, duration: 0 }]);
            setEditingSample(null);
          }}
          onClose={() => setEditingSample(null)}
        />
      )}
    </div>
  );
}