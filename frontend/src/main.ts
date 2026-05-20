import './style.css'
import Dither from 'canvas-dither'

const img: HTMLImageElement | null = document.querySelector('img')
const canvas: HTMLCanvasElement | null = document.querySelector('#V canvas')
const btnR: HTMLButtonElement | null = document.querySelector('#R')
const btnP: HTMLButtonElement | null = document.querySelector('#P')
const btnS: HTMLButtonElement | null = document.querySelector('#S')
let direction: number = 0

if (btnR) btnR.disabled = true
if (btnP) btnP.disabled = true
if (btnS) btnS.disabled = true

function onFileChange(e: Event) {
  const files = (e.target as HTMLInputElement).files
  if (!files) return
  const reader = new FileReader()
  reader.onload = f => {
    direction = 0
    if (!img) return
    img.src = f.target?.result as string
  }
  reader.readAsDataURL(files[0])
}

function onImgLoad() {
  if (!img) return
  if (!canvas) return
  const ctx = canvas.getContext('2d')
  if (!ctx) return
  const w = 384
  const h = direction & 1 ? w * img.width / img.height : w * img.height / img.width
  canvas.width = w
  canvas.height = h
  ctx.reset()
  ctx.fillStyle = '#fff'
  ctx.fillRect(0, 0, w, h)
  ctx.save()
  ctx.translate(w / 2, h / 2)
  ctx.rotate(direction * Math.PI / 2)
  if (direction & 1) {
    ctx.drawImage(img, -h / 2, -w / 2, h, w)
  } else {
    ctx.drawImage(img, -w / 2, -h / 2, w, h)
  }
  ctx.restore()
  ctx.putImageData(Dither.atkinson(ctx.getImageData(0, 0, w, h)), 0, 0)
  if (btnR) btnR.disabled = false
  if (btnP) btnP.disabled = false
  if (btnS) btnS.disabled = false
}

function imd2bin(imd: ImageData): Uint8Array {
  const w = imd.width
  const h = imd.height
  const bw = Math.ceil(w / 8)
  const data = new Uint8Array(Math.floor(w * h / 8) + 14)
  data.subarray(0, 8).set([0x1D, 0x76, 0x30, 0x00, bw & 0xff, bw >> 8, h & 0xff, h >> 8])
  data.subarray(-6).set([0x0A, 0x0A, 0x1D, 0x56, 0x41, 0x00])
  for (let x = 0; x < w; x++) {
    for (let y = 0; y < h; y++) {
      const i = (x + y * w) * 4
      if (imd.data[i] < 127) {
        data.subarray(8, -6)[Math.floor((x + y * w) / 8)] |= 0b10000000 >> x % 8
      }
    }
  }
  return data
}

function bin2imd(data: Uint8Array): ImageData {
  const w = ((data[5] << 8) | data[4]) * 8
  const h = (data[7] << 8) | data[6]
  const uint8c = new Uint8ClampedArray(w * h * 4)
  const pixelData = data.subarray(8, -6)
  for (let x = 0; x < w; x++) {
    for (let y = 0; y < h; y++) {
      const i = (x + y * w) * 4
      const b = pixelData[Math.floor((x + y * w) / 8)] & (0b10000000 >> x % 8) ? 0 : 255
      uint8c[i] = b
      uint8c[i + 1] = b
      uint8c[i + 2] = b
      uint8c[i + 3] = 255
    }
  }
  return new ImageData(uint8c, w, h)
}

function fetchMemory() {
  if (import.meta.env.DEV) return
  const color: { [key: string]: string } = {
    r: 'red',
    y: 'yellow',
    g: 'green',
    c: 'cyan',
    b: 'blue',
    m: 'magenta',
  }
  Array.from(document.querySelectorAll('#M>div')).map(async (el) => {
    el.innerHTML = ''
    const res = await fetch(`/${el.id}.bin`)
    if (res.ok) {
      const data = await res.bytes()
      const D = document.createElement('div')
      const d = document.createElement('div')
      D.style.border = `2px solid ${color[el.id]}`
      D.innerText = color[el.id]
      const b = document.createElement('button')
      b.innerText = 'Print'
      b.onclick = () => {
        fetch('/print', {
          method: 'POST',
          body: Uint8Array.from(data),
        })
      }
      const c = document.createElement('canvas')
      c.width = ((data[5] << 8) | data[4]) * 8
      c.height = (data[7] << 8) | data[6]
      const ctx = c.getContext('2d')
      if (!ctx) return
      ctx.putImageData(bin2imd(data), 0, 0)
      D.appendChild(b)
      d.appendChild(c)
      D.appendChild(d)
      el.appendChild(D)
    }
  })
}

function rotate() {
  if (!img) return
  direction = (direction + 1) & 3
  const tmp = img.src
  img.src = ''
  img.src = tmp
}

function print() {
  if (!canvas) return
  const ctx = canvas.getContext('2d')
  if (!ctx) return
  const data = imd2bin(ctx.getImageData(0, 0, canvas.width, canvas.height))
  fetch('/print', {
    method: 'POST',
    body: Uint8Array.from(data),
  })
}

async function save() {
  if (!canvas) return
  const ctx = canvas.getContext('2d')
  if (!ctx) return
  const data = imd2bin(ctx.getImageData(0, 0, canvas.width, canvas.height))
  const res = await fetch('/save?n=' + document.querySelector('select')?.value[0], {
    method: 'POST',
    body: Uint8Array.from(data),
  })
  if (res.ok) fetchMemory()
}

document.querySelector('input')?.addEventListener('change', onFileChange)
img?.addEventListener('load', onImgLoad)
btnR?.addEventListener('click', rotate)
btnP?.addEventListener('click', print)
btnS?.addEventListener('click', save)
fetchMemory()
