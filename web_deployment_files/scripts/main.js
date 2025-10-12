let hdf5_file_content = null;

var Module = {
    // Function to be called when the C++ code is to be executed
    onRuntimeInitialized: function() {
        console.log("Emscripten runtime initialized.");
        document.getElementById('run-button').addEventListener('click', runSimulation); // Add event listener to the "Run" button
    },
    // Redirect stdout and stderr from the C++ code to the browser's console
    print: (text) => console.log(text),
    printErr: (text) => console.error(text),
};

// This function is called when the user clicks the "Run Simulation" button
function runSimulation() {
    console.log("Running C++ simulation...");
    const statusElement = document.getElementById('status');
    statusElement.innerText = "Running simulation...";

    // --- Get parameters from the HTML inputs ---
    const L = document.getElementById('L').value;
    const n0 = document.getElementById('n0').value;
    const t_max = document.getElementById('t_max').value;

    try {
        // --- Call the `main` function of our C++ program ---
        // Module.callMain takes an array of strings for argc/argv
        Module.callMain(['-L', L, '-n0', n0, '--t_max', t_max]);

        // --- Read the output file from the virtual file system ---
        // FS.readFile returns a Uint8Array
        hdf5_file_content = FS.readFile('/output.h5', { encoding: 'binary' });

        statusElement.innerText = "Simulation finished. Plotting...";
        console.log(`Simulation finished. HDF5 file size: ${hdf5_file_content.length} bytes.`);

        // Now, analyze the HDF5 data
        analyzeAndPlot();

    } catch (e) {
        statusElement.innerText = `An error occurred: ${e}`;
        console.error(e);
    }
}

// This function reads the HDF5 file content and plots it
async function analyzeAndPlot() {
    if (!hdf5_file_content) {
        console.error("HDF5 file content is not available.");
        return;
    }

    // Load the hdf5-js library to read the file
    const { File } = await hdf5.h5wasm.ready;

    // The library expects a filename and the file content as a Uint8Array
    const f = new File(hdf5_file_content, 'r');
    
    // Read the time and population data just like in your Python script
    const time = f.get('/timeseries/time').to_array();
    const populationsGroup = f.get('/timeseries/populations');
    
    const plotData = [];
    for (const speciesName of populationsGroup.keys()) {
        const population = populationsGroup.get(speciesName).to_array();
        plotData.push({
            x: Array.from(time), // Convert TypedArray to regular array
            y: Array.from(population),
            mode: 'lines',
            name: speciesName
        });
    }
    
    f.close();

    // Use Plotly.js to create the plot
    const layout = {
        title: 'Population Timeseries',
        xaxis: { title: 'Time' },
        yaxis: { title: 'Population' }
    };

    Plotly.newPlot('plot-div', plotData, layout);
    document.getElementById('status').innerText = "Plotting complete.";
}
