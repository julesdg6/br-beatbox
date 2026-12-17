// Web MIDI API type definitions for TypeScript

interface MIDIAccess extends EventTarget {
  inputs: MIDIInputMap;
  outputs: MIDIMap<MIDIOutput>;
  onstatechange: ((this: MIDIAccess, ev: Event) => any) | null;
  sysexEnabled: boolean;
}

interface MIDIInputMap extends ReadableMap<string, MIDIInput> {
  forEach(callbackfn: (value: MIDIInput, key: string, parent: MIDIInputMap) => void, thisArg?: any): void;
}

interface MIDIMap<T> extends ReadableMap<string, T> {
  forEach(callbackfn: (value: T, key: string, parent: MIDIMap<T>) => void, thisArg?: any): void;
}

interface ReadableMap<K, V> {
  entries(): IterableIterator<[K, V]>;
  get(key: K): V | undefined;
  keys(): IterableIterator<K>;
  size: number;
  values(): IterableIterator<V>;
}

interface MIDIInput extends EventTarget {
  id: string;
  manufacturer?: string;
  name?: string;
  state: string;
  connection: string;
  onmidimessage: ((this: MIDIInput, ev: MIDIMessageEvent) => any) | null;
  onconnectionchange: ((this: MIDIInput, ev: Event) => any) | null;
}

interface MIDIOutput extends EventTarget {
  id: string;
  manufacturer?: string;
  name?: string;
  state: string;
  connection: string;
  send(data: number[], timestamp?: DOMHighResTimeStamp): void;
  clear(): void;
  onconnectionchange: ((this: MIDIOutput, ev: Event) => any) | null;
}

interface MIDIMessageEvent extends Event {
  data: Uint8Array | null;
  receivedTime: number;
}

interface Navigator {
  requestMIDIAccess(options?: MIDIOptions): Promise<MIDIAccess>;
}

interface MIDIOptions {
  sysex?: boolean;
}

declare global {
  interface Window {
    RequestMIDIAccess: (options?: MIDIOptions) => Promise<MIDIAccess>;
  }
}

export {};