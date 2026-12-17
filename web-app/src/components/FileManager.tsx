import { useState, useRef } from 'react';

interface Preset {
  name: string;
  padAssignments: Record<number, string>;
  groupSettings: any;
  effectValues: number[];
  createdAt: string;
}

export function FileManager() {
  const [presets, setPresets] = useState<Preset[]>([]);
  const [uploadedSamples, setUploadedSamples] = useState<Array<{ name: string; url: string; file: File }>>([]);
  const fileInputRef = useRef<HTMLInputElement>(null);

  // Load presets from localStorage on mount
  useState(() => {
    const saved = localStorage.getItem('br-beatbox-presets');
    if (saved) {
      setPresets(JSON.parse(saved));
    }
  });

  const handleFileUpload = (event: React.ChangeEvent<HTMLInputElement>) => {
    const files = event.target.files;
    if (!files) return;

    Array.from(files).forEach(file => {
      // Validate audio file type
      if (!file.type.startsWith('audio/')) {
        alert(`${file.name} is not an audio file`);
        return;
      }

      const url = URL.createObjectURL(file);
      setUploadedSamples(prev => [...prev, { name: file.name, url, file }]);
    });

    // Reset input
    if (fileInputRef.current) {
      fileInputRef.current.value = '';
    }
  };

  const savePreset = (name: string) => {
    const preset: Preset = {
      name,
      padAssignments: {}, // Would come from parent state
      groupSettings: {}, // Would come from parent state
      effectValues: [0, 0, 0, 0], // Would come from parent state
      createdAt: new Date().toISOString(),
    };

    const updatedPresets = [...presets, preset];
    setPresets(updatedPresets);
    localStorage.setItem('br-beatbox-presets', JSON.stringify(updatedPresets));
  };

  const loadPreset = (presetName: string) => {
    const preset = presets.find(p => p.name === presetName);
    if (preset) {
      // Would apply preset to parent state
      console.log('Loading preset:', preset);
    }
  };

  const deletePreset = (presetName: string) => {
    const updatedPresets = presets.filter(p => p.name !== presetName);
    setPresets(updatedPresets);
    localStorage.setItem('br-beatbox-presets', JSON.stringify(updatedPresets));
  };

  const exportPreset = (presetName: string) => {
    const preset = presets.find(p => p.name === presetName);
    if (!preset) return;

    const dataStr = JSON.stringify(preset, null, 2);
    const dataBlob = new Blob([dataStr], { type: 'application/json' });
    const url = URL.createObjectURL(dataBlob);
    const link = document.createElement('a');
    link.href = url;
    link.download = `${presetName}.json`;
    link.click();
    URL.revokeObjectURL(url);
  };

  const importPreset = (event: React.ChangeEvent<HTMLInputElement>) => {
    const file = event.target.files?.[0];
    if (!file) return;

    const reader = new FileReader();
    reader.onload = (e) => {
      try {
        const preset = JSON.parse(e.target?.result as string);
        const updatedPresets = [...presets, preset];
        setPresets(updatedPresets);
        localStorage.setItem('br-beatbox-presets', JSON.stringify(updatedPresets));
      } catch (error) {
        alert('Invalid preset file');
      }
    };
    reader.readAsText(file);

    // Reset input
    event.target.value = '';
  };

  const deleteSample = (index: number) => {
    setUploadedSamples(prev => prev.filter((_, i) => i !== index));
  };

  return (
    <div className="file-manager">
      <div className="file-manager-header">
        <h2>File Manager</h2>
        <p>Upload samples and manage presets</p>
      </div>

      <div className="file-section">
        <h3>Upload Samples</h3>
        <div className="upload-controls">
          <input
            ref={fileInputRef}
            type="file"
            accept="audio/*"
            multiple
            onChange={handleFileUpload}
            style={{ display: 'none' }}
          />
          <button 
            className="upload-btn"
            onClick={() => fileInputRef.current?.click()}
          >
            📁 Upload Audio Files
          </button>
        </div>

        {uploadedSamples.length > 0 && (
          <div className="samples-list">
            <h4>Uploaded Samples ({uploadedSamples.length})</h4>
            {uploadedSamples.map((sample, index) => (
              <div key={index} className="sample-item">
                <span className="sample-name">{sample.name}</span>
                <audio controls src={sample.url} className="sample-preview" />
                <button 
                  className="delete-btn"
                  onClick={() => deleteSample(index)}
                >
                  🗑️
                </button>
              </div>
            ))}
          </div>
        )}
      </div>

      <div className="file-section">
        <h3>Presets</h3>
        
        <div className="preset-controls">
          <input
            type="text"
            placeholder="Preset name"
            id="new-preset-name"
            className="preset-input"
          />
          <button 
            className="save-preset-btn"
            onClick={() => {
              const input = document.getElementById('new-preset-name') as HTMLInputElement;
              if (input.value.trim()) {
                savePreset(input.value.trim());
                input.value = '';
              }
            }}
          >
            💾 Save Current as Preset
          </button>

          <input
            type="file"
            accept=".json"
            onChange={importPreset}
            style={{ display: 'none' }}
            id="import-preset-input"
          />
          <button 
            className="import-btn"
            onClick={() => document.getElementById('import-preset-input')?.click()}
          >
            📥 Import Preset
          </button>
        </div>

        {presets.length > 0 ? (
          <div className="presets-list">
            <h4>Saved Presets ({presets.length})</h4>
            {presets.map(preset => (
              <div key={preset.name} className="preset-item">
                <div className="preset-info">
                  <span className="preset-name">{preset.name}</span>
                  <span className="preset-date">
                    {new Date(preset.createdAt).toLocaleDateString()}
                  </span>
                </div>
                <div className="preset-actions">
                  <button 
                    className="load-btn"
                    onClick={() => loadPreset(preset.name)}
                  >
                    ▶ Load
                  </button>
                  <button 
                    className="export-btn"
                    onClick={() => exportPreset(preset.name)}
                  >
                    📤 Export
                  </button>
                  <button 
                    className="delete-btn"
                    onClick={() => deletePreset(preset.name)}
                  >
                    🗑️
                  </button>
                </div>
              </div>
            ))}
          </div>
        ) : (
          <p>No presets saved yet</p>
        )}
      </div>
    </div>
  );
}