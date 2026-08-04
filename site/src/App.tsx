import { useEffect, useState } from 'react'
import './App.css'
import { getTemperatureF, toggleTemperatureSocketStream } from './requests/temperature_requests'
import type TemperatureResponse from './types/temperatureResponse';

const getWebSocketUrl = (suffix: string) => {
  const l = window.location;
  return ((l.protocol === "https:") ? "wss://" : "ws://") + l.host + l.pathname + suffix;
}

function App() {
  const [temp, setTemp] = useState<number | null>(null);
  const [time, setTime] = useState(new Date());
  const [connected, setConnected] = useState(false);
  const [wsConnected, setWsConnected] = useState(false);
  const webSocket = () => {
    const socket = new WebSocket(getWebSocketUrl("ws"));
    socket.onopen = () => {
      socket.send("Hello ESP32");
    }
    socket.onmessage = (event: MessageEvent) => {
      console.log(event.data);
      const strData = event.data as string;
      if (strData[0] === '{') {
        try {
          const response = JSON.parse(strData) as TemperatureResponse;
          setTemp(response.temperature);
          setTime(new Date());
        } catch (err) {
          console.error(err);
        }
      } else if (strData === "connected") {
        setWsConnected(true);
      }
    }
    socket.onerror = (err) => {
      setWsConnected(false);
      console.error(err);
    };
    socket.onclose = (event) => {
      setWsConnected(false);
      console.log(event);
    };
  }

  useEffect(() => {
    webSocket();
  }, []);

  const handleSubmit = (e: React.SubmitEvent) => {
    e.preventDefault();
  }

  const handleCheck = async (e: React.ChangeEvent<HTMLInputElement>) => {
    const newConnected = Boolean(e.target.checked);
    const response = await toggleTemperatureSocketStream(newConnected);
    if (response) {
      setConnected(newConnected);
    }
  }

  const getTemperature = async () => {
    try {
      const response = await getTemperatureF();
      setTemp(response.temperature);
      setTime(new Date());
    } catch (err) {
      console.error(err);
    }
  }

  const formattedTime = time.toLocaleTimeString();

  return (
    <>
      <section id="center">
        <div>
          <h1>Temperature Reader</h1>
        </div>
        <button
          type="button"
          className="counter"
          onClick={getTemperature}
          disabled={connected}
        >
          {connected ? 'Streaming' : 'Get the Temperature'}
        </button>
        <p>
          {temp === null
            ? 'No temperature received'
            : `The temperature at ${formattedTime} is ${temp.toFixed(1)}°F`}
        </p>
        <form onSubmit={handleSubmit}>
          <label id="connected-label" htmlFor="connected-input">Connected: </label>
          <input
            id="connected-input"
            type='checkbox'
            checked={connected}
            onChange={handleCheck}
            disabled={!wsConnected}
          />
        </form>
      </section>
      <section id="spacer"></section>
    </>
  )
}

export default App
