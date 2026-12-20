# Student Project Portfolio

A collection of three coursework projects demonstrating introductory data
science, object-oriented programming, and console-game development.

## Projects

### Bitcoin Price Prediction

An interactive Python program that fits a linear regression model to historical
Bitcoin closing prices, reports chronological hold-out metrics, predicts prices
for user-selected future dates, and plots the results. The bundled
[Figure 1](bitcoin-price-prediction/assets/Figure_1.png) is an example output.

The model is for educational purposes only. Linear regression is a simplified
baseline and its predictions are not financial advice.

### Smart Factory Automation

A C++11 console simulation of a factory production line. It demonstrates
object-oriented design and data structures including queues, stacks, a linked
list, and a binary search tree. The program also supports persistent records
and a built-in demonstration.

### Tic-Tac-Toe Game

A two-player console game written in C++. The board uses numbered positions;
players take turns placing and moving marks.

## Repository layout

```text
bitcoin-price-prediction/
  assets/       Example chart
  data/         Included Excel workbooks
  docs/         Project report and presentation
  legacy/       Earlier version without the accuracy evaluation
  outputs/      Generated predictions (created when the script runs)
smart-factory-automation/
tic-tac-toe/
```

## Requirements

- Python 3.9 or newer and pip for the Bitcoin project.
- A C++11-compatible compiler, such as GCC/MinGW-w64, for the C++ projects.
- Windows is required for Tic-Tac-Toe as currently written because it clears
  the console with `system("cls")`.

## Setup and run

### Bitcoin Price Prediction (Python)

Run these commands from the repository root in PowerShell:

```powershell
cd bitcoin-price-prediction
python -m venv .venv
.\.venv\Scripts\Activate.ps1
python -m pip install -r requirements.txt
python .\bitcoin_price_prediction.py
```

When prompted, enter a positive number of days into the future or `exit` to
finish. The script reads `data/BTC_MERGED_DATA.xlsx` and saves the processed
historical data and predictions to `outputs/BTC_Price_Predictions.xlsx`.

The final 20% of observations, in date order, are held out to report R-squared,
mean absolute error, and root mean squared error. The model is then retrained on
the full dataset before generating future predictions. These scores describe
historical hold-out performance and do not guarantee future results.

### Smart Factory Automation (C++)

From the repository root, compile with GCC/MinGW-w64:

```powershell
g++ -std=c++11 .\smart-factory-automation\smart_factory_automation.cpp -o .\smart_factory_automation.exe
.\smart_factory_automation.exe
```

The program creates `factory_records.txt` in its current working directory
when records are saved.

### Tic-Tac-Toe Game (C++)

From the repository root, compile and run:

```powershell
g++ -std=c++11 .\tic-tac-toe\tic_tac_toe.cpp -o .\tic_tac_toe.exe
.\tic_tac_toe.exe
```

## Data and supporting materials

The Bitcoin script uses the included merged workbook. The original exchange
workbooks and processed workbook are retained in `bitcoin-price-prediction/data`
for reference. The report and presentation are in
`bitcoin-price-prediction/docs`.

## Notes

- The Python project does not require credentials or an `.env` file.
- Generated Python environments, prediction outputs, executables, and factory
  records are excluded from version control.
- The smart factory source contains coursework attribution details; review them
  before changing this repository's visibility.
