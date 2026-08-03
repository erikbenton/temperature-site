import type TemperatureResponse from "../types/temperatureResponse";

export async function getTemperatureF(): Promise<TemperatureResponse> {

  const response = await fetch(`/api/temperature`);

  if (!response.ok) {
    throw new Error('Unable to GET temperature.');
  }

  return (await response.json()) as TemperatureResponse;
}

export async function toggleTemperatureSocketStream(connected: boolean): Promise<boolean> {
  const config = {
    method: 'POST',
    headers: {
      'Accept': 'application/json',
      'Content-Type': 'application/json'
    },
    body: JSON.stringify({ connected })
  };

  const response = await fetch(`/ws/connect`, config);

  return response.ok;
}

const services = {
  getTemperatureF
}

export default services;