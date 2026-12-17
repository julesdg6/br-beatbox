import React from 'react';

interface PadGridProps {
  activePads: Set<number>;
  onPadClick: (padIndex: number, group: number) => void;
}

const PadGrid: React.FC<PadGridProps> = ({ activePads, onPadClick }) => {
  const pads = Array.from({ length: 64 }, (_, index) => {
    const group = Math.floor(index / 16);
    const padInGroup = index % 16;
    const isActive = activePads.has(index);
    
    return (
      <div
        key={index}
        className={`pad group-${group} ${isActive ? 'active' : ''}`}
        onClick={() => onPadClick(padInGroup, group)}
      >
        {padInGroup + 1}
      </div>
    );
  });

  return (
    <div className="pad-grid">
      {pads}
    </div>
  );
};

export default PadGrid;