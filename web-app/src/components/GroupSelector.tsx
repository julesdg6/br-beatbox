import React from 'react';

interface GroupSelectorProps {
  currentGroup: number;
  onGroupChange: (group: number) => void;
}

const GroupSelector: React.FC<GroupSelectorProps> = ({ currentGroup, onGroupChange }) => {
  const groups = [
    { id: 0, name: 'Drums', color: '#ff6b35' },
    { id: 1, name: 'Percussion', color: '#4ade80' },
    { id: 2, name: 'Bass', color: '#60a5fa' },
    { id: 3, name: 'Melody', color: '#f472b6' }
  ];

  return (
    <div className="group-selector">
      {groups.map((group) => (
        <button
          key={group.id}
          className={`group-btn ${currentGroup === group.id ? 'active' : ''}`}
          onClick={() => onGroupChange(group.id)}
          style={{
            borderColor: currentGroup === group.id ? group.color : '#555',
            backgroundColor: currentGroup === group.id ? group.color : '#333'
          }}
        >
          {group.name}
        </button>
      ))}
    </div>
  );
};

export default GroupSelector;