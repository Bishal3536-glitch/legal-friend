const pdfjsLib = window['pdfjs-dist/build/pdf'];
pdfjsLib.GlobalWorkerOptions.workerSrc = 'https://cdnjs.cloudflare.com/ajax/libs/pdf.js/3.4.120/pdf.worker.min.js';

let pdfDoc = null;
let selectedFile = null; // Store the file globally for the button click
const canvas = document.getElementById('pdf-canvas');
const ctx = canvas.getContext('2d');

// 1. Handle File Selection and Rendering
document.getElementById('upload-pdf').addEventListener('change', async (e) => {
    selectedFile = e.target.files[0];
    if (!selectedFile) return;

    const reader = new FileReader();
    reader.onload = async function() {
        const typedarray = new Uint8Array(this.result);
        pdfDoc = await pdfjsLib.getDocument(typedarray).promise;
        renderPage(1); // Show the first page
        
        // Visual feedback that file is ready
        console.log("PDF loaded and ready for analysis.");
    };
    reader.readAsArrayBuffer(selectedFile);
});

// 2. Dedicated Button for AI Analysis
// Assumes you have <button id="analyze-btn"> in your HTML
document.getElementById('analyze-btn').addEventListener('click', async () => {
    if (!selectedFile) {
        alert("Please select a PDF first!");
        return;
    }

    // Show loading state
    document.getElementById('risk-value').innerText = "Analyzing...";
    
    const formData = new FormData();
    formData.append("file", selectedFile);

    try {
        const response = await fetch('/analyze', { 
            method: 'POST', 
            body: formData 
        });

        if (!response.ok) throw new Error("Server error");

        const data = await response.json();
        displayAnalysis(data);
    } catch (error) {
        console.error("Upload failed:", error);
        document.getElementById('risk-value').innerText = "Error";
    }
});

async function renderPage(num) {
    const page = await pdfDoc.getPage(num);
    const viewport = page.getViewport({ scale: 1.5 });
    canvas.height = viewport.height;
    canvas.width = viewport.width;

    await page.render({ canvasContext: ctx, viewport: viewport }).promise;
}

function displayAnalysis(data) {
    // Update the UI with data from your C++ backend
    document.getElementById('risk-value').innerText = (data.risk_score || "0") + "/10";
    document.getElementById('tips-container').innerText = data.negotiation_tips || "No tips found.";
}