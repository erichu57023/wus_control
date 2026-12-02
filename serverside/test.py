import asyncio
from wus_server import WUS_Server

ff = 565000 # Hz
prf = 200 # Hz
dc = 50 # %
n_stims = 3
stim_on = 0.2 # s
stim_period = 5 # s

async def main():
    server = WUS_Server()
    async with server:
        await server.set_frequency_hz(ff)
        await server.set_pulse_count(0)
        await server.set_burst_dc(dc)
        await server.set_burst_period_us(1e6 / prf)
        await server.set_stim_dc(stim_on / stim_period * 100)
        await server.set_stim_period_us(stim_period * 1e6)
        
        stim_off = stim_period - stim_on
        timeout = n_stims * stim_period - (stim_off * .95)
        await server.set_timeout_ms(timeout * 1e6)

        await server.start()
        await asyncio.sleep(timeout)
        await server.stop()
        # print(await server.get_all_settings())

asyncio.run(main())
