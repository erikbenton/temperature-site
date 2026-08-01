import { useState } from 'react'
import './App.css'
import { getTemperatureF } from './requests/temperature_requests'

function App() {
  const [temp, setTemp] = useState<number | null>(null);
  const [time, setTime] = useState(new Date());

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
        >
          Get the Temperature
        </button>
        <p>
          {temp === null
            ? 'No temperature received'
            : `The temperature at ${formattedTime} is ${temp.toFixed(1)}°F`}
        </p>
      </section>
      <section id="spacer"></section>
    </>
  )
}

export default App
