const canvas = document.querySelector("#rose");
const context = canvas.getContext("2d");
const replayButton = document.querySelector("#replay");
const reducedMotion = window.matchMedia("(prefers-reduced-motion: reduce)");

const width = 600;
const height = 680;
const flower = { x: 300, y: 242 };
const rings = [
  { count: 12, radius: 5, length: 216, petalWidth: 75, offset: 0.08 },
  { count: 10, radius: 10, length: 181, petalWidth: 68, offset: 0.37 },
  { count: 8, radius: 14, length: 150, petalWidth: 61, offset: 0.04 },
  { count: 7, radius: 17, length: 118, petalWidth: 53, offset: 0.43 },
  { count: 6, radius: 20, length: 86, petalWidth: 44, offset: 0.1 },
  { count: 5, radius: 22, length: 55, petalWidth: 35, offset: 0.52 },
];
const stars = Array.from({ length: 42 }, (_, index) => {
  const angle = index * 2.399963;
  const distance = 55 + ((index * 67) % 310);
  return {
    x: flower.x + Math.cos(angle) * distance,
    y: flower.y + Math.sin(angle) * distance * 0.82,
    size: 0.7 + ((index * 19) % 10) / 10,
    phase: index * 0.71,
  };
});

let pixelRatio = 1;
let animationFrame = 0;
let elapsed = 0;
let lastTimestamp = 0;

function resizeCanvas() {
  const bounds = canvas.getBoundingClientRect();
  pixelRatio = Math.min(window.devicePixelRatio || 1, 2);
  canvas.width = Math.round(bounds.width * pixelRatio);
  canvas.height = Math.round(bounds.height * pixelRatio);
  render(elapsed);
}

function easeOut(value) {
  return 1 - (1 - value) ** 3;
}

function drawStars(time) {
  for (const star of stars) {
    const shimmer = 0.22 + (Math.sin(time * 1.4 + star.phase) + 1) * 0.2;
    context.globalAlpha = shimmer;
    context.fillStyle = "#f4c3ce";
    context.beginPath();
    context.arc(star.x, star.y, star.size, 0, Math.PI * 2);
    context.fill();
  }
  context.globalAlpha = 1;
}

function drawStem(growth) {
  const groundY = 631;
  const stemEnd = flower.y + 110;
  const visibleEnd = stemEnd + (groundY - stemEnd) * growth;

  context.save();
  context.lineCap = "round";
  context.lineWidth = 5;
  context.strokeStyle = "#456c57";
  context.beginPath();
  context.moveTo(flower.x, stemEnd);
  context.bezierCurveTo(flower.x - 12, stemEnd + 120, flower.x + 16, stemEnd + 235, flower.x - 2, visibleEnd);
  context.stroke();

  context.lineWidth = 1.2;
  context.strokeStyle = "rgba(181, 205, 143, .52)";
  context.beginPath();
  context.moveTo(flower.x - 1, stemEnd + 5);
  context.bezierCurveTo(flower.x - 8, stemEnd + 130, flower.x + 13, stemEnd + 230, flower.x + 1, visibleEnd - 3);
  context.stroke();

  drawLeaf(flower.x - 2, stemEnd + 128, -1, Math.min(growth / 0.48, 1));
  drawLeaf(flower.x + 4, stemEnd + 226, 1, Math.max((growth - 0.48) / 0.45, 0));
  context.restore();

  context.fillStyle = "rgba(111, 92, 82, .45)";
  context.beginPath();
  context.ellipse(flower.x, groundY + 1, 46, 5, 0, 0, Math.PI * 2);
  context.fill();
}

function drawLeaf(x, y, direction, growth) {
  if (growth < 0.16) return;
  const leafProgress = Math.min((growth - 0.16) / 0.4, 1);
  context.save();
  context.translate(x, y);
  context.scale(direction * leafProgress, leafProgress);
  context.fillStyle = "#315644";
  context.strokeStyle = "rgba(174, 202, 137, .55)";
  context.lineWidth = 1;
  context.beginPath();
  context.moveTo(0, 0);
  context.bezierCurveTo(32, -40, 79, -47, 98, -19);
  context.bezierCurveTo(74, 9, 35, 18, 0, 0);
  context.closePath();
  context.fill();
  context.stroke();
  context.beginPath();
  context.moveTo(4, -1);
  context.quadraticCurveTo(49, -19, 89, -23);
  context.stroke();
  context.restore();
}

function tracePetal(length, petalWidth) {
  context.beginPath();
  context.moveTo(0, 0);
  context.bezierCurveTo(-petalWidth * 0.92, -length * 0.25, -petalWidth * 0.61, -length * 0.8, 0, -length);
  context.bezierCurveTo(petalWidth * 0.61, -length * 0.8, petalWidth * 0.92, -length * 0.25, 0, 0);
  context.closePath();
}

function drawPetal(ring, index, ringIndex, opening, time) {
  const angle = (index / ring.count) * Math.PI * 2 + ring.offset + ringIndex * 0.11;
  const radius = ring.radius * (0.25 + 0.75 * opening);
  const length = ring.length * (0.32 + 0.68 * opening);
  const petalWidth = ring.petalWidth * (0.64 + 0.36 * opening);
  const sway = Math.sin(time * 0.65 + angle + ringIndex) * 0.012 * opening;
  const x = flower.x + Math.cos(angle) * radius;
  const y = flower.y + Math.sin(angle) * radius;

  context.save();
  context.translate(x, y);
  context.rotate(angle + Math.PI / 2 + sway);
  tracePetal(length, petalWidth);
  const fill = context.createLinearGradient(0, 0, 0, -length);
  fill.addColorStop(0, "#a82b55");
  fill.addColorStop(0.42, ringIndex < 2 ? "#db4c79" : "#c83e6b");
  fill.addColorStop(1, ringIndex < 2 ? "#f38aa2" : "#e97591");
  context.globalAlpha = Math.min(1, opening * 1.4);
  context.shadowColor = "rgba(239, 87, 130, .24)";
  context.shadowBlur = 12;
  context.fillStyle = fill;
  context.fill();
  context.shadowBlur = 0;
  context.strokeStyle = "rgba(255, 170, 190, .53)";
  context.lineWidth = 1;
  context.stroke();

  context.save();
  tracePetal(length, petalWidth);
  context.clip();
  context.font = `600 ${ringIndex < 2 ? 11 : 9}px Georgia, serif`;
  context.textAlign = "center";
  context.textBaseline = "middle";
  context.fillStyle = `rgba(255, 225, 233, ${0.34 + opening * 0.25})`;
  for (let row = 1; row <= 5; row += 1) {
    const yText = -length * (0.18 + row * 0.115);
    const shift = row % 2 === 0 ? 37 : 0;
    for (let xText = -petalWidth; xText < petalWidth; xText += 76) {
      context.fillText("I LOVE YOU", xText + shift, yText, 72);
    }
  }
  context.restore();
  context.restore();
}

function drawCenter(time) {
  const pulse = 1 + Math.sin(time * 1.8) * 0.035;
  const glow = context.createRadialGradient(flower.x, flower.y, 3, flower.x, flower.y, 40);
  glow.addColorStop(0, "rgba(255, 208, 142, .94)");
  glow.addColorStop(0.28, "rgba(255, 153, 126, .78)");
  glow.addColorStop(1, "rgba(245, 111, 135, 0)");
  context.fillStyle = glow;
  context.beginPath();
  context.arc(flower.x, flower.y, 40 * pulse, 0, Math.PI * 2);
  context.fill();

  context.fillStyle = "#ffd79c";
  for (let index = 0; index < 9; index += 1) {
    const angle = index * (Math.PI * 2 / 9);
    context.beginPath();
    context.arc(flower.x + Math.cos(angle) * 10, flower.y + Math.sin(angle) * 10, 1.5, 0, Math.PI * 2);
    context.fill();
  }
  context.fillStyle = "#fff0c1";
  context.beginPath();
  context.arc(flower.x, flower.y, 4.5, 0, Math.PI * 2);
  context.fill();
}

function render(time) {
  const bounds = canvas.getBoundingClientRect();
  if (!bounds.width || !bounds.height) return;

  context.setTransform(pixelRatio, 0, 0, pixelRatio, 0, 0);
  context.clearRect(0, 0, bounds.width, bounds.height);
  const scale = Math.min(bounds.width / width, bounds.height / height);
  context.translate((bounds.width - width * scale) / 2, (bounds.height - height * scale) / 2);
  context.scale(scale, scale);

  drawStars(time);
  const bloom = easeOut(Math.min(time / 7, 1));
  drawStem(easeOut(Math.min(time / 3.5, 1)));

  for (let ringIndex = 0; ringIndex < rings.length; ringIndex += 1) {
    const ringStart = 0.35 + ringIndex * 0.38;
    const ringOpening = easeOut(Math.max(0, Math.min((time - ringStart) / 2.6, 1)));
    const opening = Math.max(0.12, bloom * 0.35 + ringOpening * 0.65);
    for (let index = 0; index < rings[ringIndex].count; index += 1) {
      drawPetal(rings[ringIndex], index, ringIndex, opening, time);
    }
  }
  drawCenter(time);
}

function animate(timestamp) {
  if (!lastTimestamp) lastTimestamp = timestamp;
  elapsed += Math.min((timestamp - lastTimestamp) / 1000, 0.05);
  lastTimestamp = timestamp;
  render(elapsed);
  animationFrame = window.requestAnimationFrame(animate);
}

function play() {
  if (animationFrame) window.cancelAnimationFrame(animationFrame);
  animationFrame = 0;
  lastTimestamp = 0;
  if (reducedMotion.matches) {
    elapsed = 9;
    render(elapsed);
    return;
  }
  animationFrame = window.requestAnimationFrame(animate);
}

replayButton.addEventListener("click", () => {
  elapsed = 0;
  play();
});

window.addEventListener("resize", resizeCanvas);
reducedMotion.addEventListener("change", play);
resizeCanvas();
play();
