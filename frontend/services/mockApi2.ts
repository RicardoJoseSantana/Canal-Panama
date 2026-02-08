// services/mockApi.ts

import { ControlCommand, HistoricalData, LockLevel, SystemStatus } from '../types.ts';

// La dirección de tu servidor Flask
// se deja vacio para npm run build, para servidor local IP
//const API_BASE_URL = 'http://IP:5000';

// Si Flask sirve el frontend, basta con un string vacío o la ruta relativa
const API_BASE_URL = (import.meta as any).env.VITE_API_URL || '';

export const fetchSystemStatus = async (): Promise<SystemStatus> => {
  const response = await fetch(`${API_BASE_URL}/api/system_status`);
  if (!response.ok) throw new Error('Error de red al obtener el estado del sistema');
  return await response.json();
};

export const fetchLevels = async (): Promise<LockLevel[]> => {
  const response = await fetch(`${API_BASE_URL}/api/levels`);
  if (!response.ok) throw new Error('Error de red al obtener los niveles');
  return await response.json();
};

export const fetchHistory = async (): Promise<HistoricalData[]> => {
  const response = await fetch(`${API_BASE_URL}/api/history/levels`);
  if (!response.ok) throw new Error('Error de red al obtener el historial');
  return await response.json();
};

export const sendCommand = async (command: ControlCommand): Promise<{ success: boolean; message: string }> => {
  // Por ahora, no enviamos contraseña
  const response = await fetch(`${API_BASE_URL}/api/action`, {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify({ command: command }),
  });
  return await response.json();
};