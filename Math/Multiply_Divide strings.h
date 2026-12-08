string Divide(const string& num, int divisor) {
    string q = "";
    int r = 0;
    for (char c : num) {
        r = r * 10 + (c - '0');
        int qDigit = r / divisor;
        q.push_back(qDigit + '0');
        r %= divisor;
    }
    size_t pos = q.find_first_not_of('0');
    if (pos != string::npos)
        return q.substr(pos);
    else
        return "0";
}

string multiply(const string& num1, const string& num2) {
    if (num1 == "0" || num2 == "0")
        return "0";
    int n = num1.size();
    int m = num2.size();
    vector<int> result(n + m, 0);
    for (int i = n - 1; i >= 0; i--) {
        for (int j = m - 1; j >= 0; j--) {
            int digit1 = num1[i] - '0';
            int digit2 = num2[j] - '0';
            int prod = digit1 * digit2;
            int posLow = i + j + 1;
            int posHigh = i + j;
            int sum = prod + result[posLow];
            result[posLow] = sum % 10;
            result[posHigh] += sum / 10;
        }
    }
    string product;
    for (int digit : result) {
        if (!(product.empty() && digit == 0))
            product.push_back(digit + '0');
    }
    return product.empty() ? "0" : product;
}