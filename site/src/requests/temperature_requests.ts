import type TemperatureResponse from "../types/temperatureResponse";

export async function getTemperatureF(): Promise<TemperatureResponse> {

  const response = await fetch(`/api/temperature`);

  if (!response.ok) {
    throw new Error('Unable to GET temperature.');
  }

  return (await response.json()) as TemperatureResponse;
}

const services = {
  getTemperatureF
}

export default services;