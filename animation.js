/**
 * Animation Module
 * Handles packet flight animations
 */

const ANIMATION_DURATION = 1500; // Time in ms to cross screen

/**
 * Animate a packet
 * @param {number} seq - Sequence number
 * @param {boolean} isAck - If true, packet is an ACK (Blue, goes Right to Left)
 * @param {boolean} isLost - If true, packet fades out mid-way
 */
function animatePacket(seq, isAck = false, isLost = false) {
    const area = document.getElementById('animation-area');
    if (!area) return;

    // Create the packet element
    const packet = document.createElement('div');
    packet.className = 'flying-packet';
    if (isAck) packet.classList.add('ack'); // Blue color for ACKs
    
    packet.textContent = seq;
    area.appendChild(packet);

    // --- DIRECTION CONFIGURATION ---
    // Data packets: Left -> Right (Sender to Receiver)
    // ACK packets: Right -> Left (Receiver to Sender)
    
    let startX = area.offsetWidth * 0.10; // Left side (10%)
    let endX = area.offsetWidth * 0.90;   // Right side (90%)
    
    // FIX: Reverse direction for ACKs
    if (isAck) {
        // Swap start and end: ACKs go from right (receiver) to left (sender)
        [startX, endX] = [endX, startX];
    }
    // -----------------------------

    packet.style.left = startX + 'px';
    packet.style.top = '80px'; // Vertically centered in the animation panel

    let startTime = null;

    function step(timestamp) {
        if (!startTime) startTime = timestamp;
        const progress = Math.min((timestamp - startTime) / ANIMATION_DURATION, 1);

        // Calculate current position
        // Linear interpolation: start + (difference * progress)
        const currentX = startX + ((endX - startX) * progress);
        packet.style.left = currentX + 'px';

        // Optional: Add a bounce/arc effect
        // 80 is the base top position, -50 is the peak of the arc
        const arc = Math.sin(progress * Math.PI) * 50;
        packet.style.top = (80 - arc) + 'px';

        // Handle Loss Animation (fade out)
        if (isLost && progress > 0.5) {
            packet.style.opacity = 1 - ((progress - 0.5) * 2);
        }

        if (progress < 1) {
            requestAnimationFrame(step);
        } else {
            // Animation Finished
            if (packet.parentNode) {
                area.removeChild(packet);
            }
        }
    }

    // Start the animation loop
    requestAnimationFrame(step);
}

/**
 * Clear all animations
 */
function clearAnimations() {
    const area = document.getElementById('animation-area');
    if (area) area.innerHTML = '';
}